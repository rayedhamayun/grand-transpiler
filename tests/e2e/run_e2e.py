#!/usr/bin/env python3
"""Differential end-to-end test.

For each program in tests/programs, for each source language, run the source
through a small driver, translate it to every language (including itself), run
each translation the same way, and compare stdout. A translated program must
also survive a round trip back to its source language.

Equivalent versions of a program must agree with each other unless the
program's directory contains a `languages_differ` marker.

Everything is batched so the whole suite takes about a minute:

1. Translations run through `grandc --batch`, a few processes in parallel.
2. Every program of one language is compiled and run together: Java units in
   their own packages, compiled by a few javac processes and run in one JVM;
   C# units in their own namespaces, built as a few projects; TypeScript units
   as modules imported by one Node process. A driver runs each unit in turn
   and records what it printed.
3. If a batch fails to compile, its units are compiled and run one at a time,
   so the failure is pinned to the program that caused it.

usage: run_e2e.py <grandc> <programs-dir> [program ...]
Set E2E_JOBS to change how many processes run at once (default: CPU count).
"""

import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

LANGUAGES = {"java": "java", "csharp": "cs", "typescript": "ts"}
JOBS = int(os.environ.get("E2E_JOBS", os.cpu_count() or 1))
TIMEOUT = 300

CSPROJ = """<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <OutputType>Exe</OutputType>
    <TargetFramework>net8.0</TargetFramework>
    <Nullable>disable</Nullable>
    <ImplicitUsings>disable</ImplicitUsings>
    <StartupObject>{startup}</StartupObject>
    <TreatWarningsAsErrors>false</TreatWarningsAsErrors>
    <NoWarn>$(NoWarn);CS0162;CS0168;CS0219;CS0414;CS1717;CS8981</NoWarn>
  </PropertyGroup>
</Project>
"""

JAVA_DRIVER = r"""
import java.io.*;
import java.lang.reflect.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;

public class RunAll {
    public static void main(String[] args) throws Exception {
        PrintStream original = System.out;
        Path out = Paths.get(args[1]);
        for (String line : Files.readAllLines(Paths.get(args[0]))) {
            String[] parts = line.split(" ");
            String id = parts[0];
            boolean entry = parts[1].equals("1");
            ByteArrayOutputStream buffer = new ByteArrayOutputStream();
            System.setOut(new PrintStream(buffer, true, "UTF-8"));
            String error = null;
            try {
                Class<?> prog = Class.forName(id + ".Prog");
                Method method = entry ? prog.getDeclaredMethod("main", String[].class)
                                      : prog.getDeclaredMethod("run");
                method.setAccessible(true);
                if (entry) method.invoke(null, (Object) new String[0]);
                else method.invoke(null);
            } catch (InvocationTargetException e) {
                error = e.getCause().toString();
            } catch (Throwable e) {
                error = e.toString();
            } finally {
                System.out.flush();
                System.setOut(original);
            }
            Files.write(out.resolve(id + ".txt"), buffer.toByteArray());
            if (error != null)
                Files.write(out.resolve(id + ".err"), error.getBytes(StandardCharsets.UTF_8));
        }
    }
}
"""

CSHARP_DRIVER = r"""
using System;
using System.IO;
using System.Reflection;
using System.Text;

public class RunAll
{
    public static void Main(string[] args)
    {
        TextWriter original = Console.Out;
        foreach (string line in File.ReadAllLines(args[0]))
        {
            string[] parts = line.Split(' ');
            string id = parts[0];
            bool entry = parts[1] == "1";
            StringWriter buffer = new StringWriter();
            Console.SetOut(buffer);
            string error = null;
            try
            {
                Type prog = Assembly.GetExecutingAssembly().GetType(id + ".Prog");
                BindingFlags flags = BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Static;
                MethodInfo method = prog.GetMethod(entry ? "Main" : "run", flags);
                method.Invoke(null, method.GetParameters().Length == 0 ? null : new object[] { new string[0] });
            }
            catch (TargetInvocationException e)
            {
                error = e.InnerException.GetType().Name + ": " + e.InnerException.Message;
            }
            catch (Exception e)
            {
                error = e.GetType().Name + ": " + e.Message;
            }
            finally
            {
                Console.SetOut(original);
            }
            UTF8Encoding utf8 = new UTF8Encoding(false);
            File.WriteAllText(Path.Combine(args[1], id + ".txt"), buffer.ToString(), utf8);
            if (error != null)
                File.WriteAllText(Path.Combine(args[1], id + ".err"), error, utf8);
        }
    }
}
"""

NODE_DRIVER = r"""
import fs from "node:fs";
import path from "node:path";
import util from "node:util";
import { pathToFileURL } from "node:url";

const [list, out] = process.argv.slice(2);
const log = console.log;
const write = process.stdout.write;
for (const line of fs.readFileSync(list, "utf8").split("\n")) {
    if (!line.trim()) continue;
    const [id, entry] = line.trim().split(" ");
    const chunks = [];
    console.log = (...args) => { chunks.push(util.format(...args) + "\n"); };
    process.stdout.write = (text) => { chunks.push(String(text)); return true; };
    let error = null;
    try {
        const module = await import(pathToFileURL(path.resolve(id + ".ts")).href);
        if (entry !== "1") module.run();
    } catch (e) {
        error = String(e);
    } finally {
        console.log = log;
        process.stdout.write = write;
    }
    fs.writeFileSync(path.join(out, id + ".txt"), chunks.join(""));
    if (error !== null) fs.writeFileSync(path.join(out, id + ".err"), error);
}
"""


def run(command, cwd=None, timeout=TIMEOUT):
    result = subprocess.run(command, cwd=cwd, capture_output=True, encoding="utf-8",
                            errors="replace", timeout=timeout)
    if result.returncode != 0:
        raise RuntimeError(f"{' '.join(map(str, command))} failed:\n{result.stdout}\n{result.stderr}")
    return result.stdout


def split(items, parts):
    parts = max(1, min(parts, len(items)))
    return [items[i::parts] for i in range(parts)]


class Unit:
    """One program in one language: a source, a translation or a round trip."""

    def __init__(self, uid, path, language, entry):
        self.id = uid
        self.path = path
        self.language = language
        self.entry = entry
        self.output = None
        self.error = None


# ---------------------------------------------------------------------------
# Translation
# ---------------------------------------------------------------------------

def translate_all(grandc, jobs, root):
    """jobs: (input, language, output). Returns {output: error message or None}."""
    results = {}
    if not jobs:
        return results

    def batch(index, chunk):
        jobs_file = root / f"jobs{index}.tsv"
        jobs_file.write_text("".join(f"{i}\t{lang}\t{o}\tProg\n" for i, lang, o in chunk),
                             encoding="utf-8")
        found = {}
        for line in run([grandc, "--batch", str(jobs_file)]).splitlines():
            fields = line.split("\t")
            found[fields[1]] = None if fields[0] == "ok" else fields[2] if len(fields) > 2 else "failed"
        return found

    with ThreadPoolExecutor(JOBS) as pool:
        for found in pool.map(lambda args: batch(*args), enumerate(split(jobs, JOBS))):
            results.update(found)
    return {str(o): results.get(str(o), "no result") for _, _, o in jobs}


# ---------------------------------------------------------------------------
# Running: each language's units together
# ---------------------------------------------------------------------------

def read_results(units, out):
    for unit in units:
        text = out / f"{unit.id}.txt"
        err = out / f"{unit.id}.err"
        if text.exists():
            unit.output = text.read_text(encoding="utf-8", errors="replace").replace("\r\n", "\n")
        else:
            unit.error = unit.error or "did not run"
        if err.exists():
            unit.error = "threw " + err.read_text(encoding="utf-8", errors="replace")


def write_list(units, path):
    path.write_text("".join(f"{u.id} {1 if u.entry else 0}\n" for u in units), encoding="utf-8")


def java_sources(units, src):
    for unit in units:
        package = src / unit.id
        package.mkdir(parents=True, exist_ok=True)
        (package / "Prog.java").write_text(f"package {unit.id};\n" +
                                           unit.path.read_text(encoding="utf-8"), encoding="utf-8")
    return [str(src / u.id / "Prog.java") for u in units]


def failing_units(units, error, pattern):
    """The units a compiler's errors name, if it names some but not all."""
    named = set(re.findall(pattern, str(error)))
    failing = [u for u in units if u.id in named]
    return failing if failing and len(failing) < len(units) else None


JAVA_ERROR = r"[\\/](u\d+)[\\/]Prog\.java:\d+: error"
CSHARP_ERROR = r"[\\/](u\d+)\.cs\(\d+,\d+\): error"


def java_batch(units, folder, attempt=0):
    """Compiles Java units together. Returns the units that did not compile
    with the others, and the classes folder of those that did, if any. A
    failure is retried without the units the errors name, so one bad unit
    does not send the whole batch to be compiled unit by unit."""
    classes = folder / "classes"
    files = java_sources(units, folder / "src")
    try:
        run(["javac", "-encoding", "UTF-8", "-nowarn", "-d", str(classes)] + files)
    except RuntimeError as error:
        failing = failing_units(units, error, JAVA_ERROR)
        if failing is None or attempt > 2:
            return units, None
        rest = [u for u in units if u not in failing]
        more, compiled = java_batch(rest, folder / f"retry{attempt}", attempt + 1)
        return failing + more, compiled
    return [], classes


def run_java(units, root):
    folder = root / "java"
    folder.mkdir()
    chunks = split(units, JOBS)
    with ThreadPoolExecutor(JOBS) as pool:
        results = list(pool.map(lambda c: java_batch(c[1], folder / f"b{c[0]}"),
                                enumerate(chunks)))
    failed = sum((f for f, _ in results), [])
    # Units that did not compile with their batch: each on its own.
    good = [u for u in units if u not in failed]

    def single(unit):
        try:
            files = java_sources([unit], folder / unit.id / "src")
            run(["javac", "-encoding", "UTF-8", "-nowarn", "-d", str(folder / unit.id / "classes")]
                + files)
            return unit
        except RuntimeError as error:
            unit.error = f"does not compile: {error}"
            return None

    with ThreadPoolExecutor(JOBS) as pool:
        alone = [u for u in pool.map(single, failed) if u]
    classpath = [str(classes) for _, classes in results if classes]
    classpath += [str(folder / u.id / "classes") for u in alone]
    driver = folder / "driver"
    driver.mkdir()
    (driver / "RunAll.java").write_text(JAVA_DRIVER, encoding="utf-8")
    run(["javac", "-d", str(driver), str(driver / "RunAll.java")])
    out = folder / "out"
    out.mkdir()
    ran = good + alone
    write_list(ran, folder / "units.txt")
    run(["java", "-Dfile.encoding=UTF-8", "-cp", os.pathsep.join([str(driver)] + classpath),
         "RunAll", str(folder / "units.txt"), str(out)])
    read_results(ran, out)


def csharp_wrap(unit):
    text = unit.path.read_text(encoding="utf-8")
    usings = [line for line in text.splitlines() if line.startswith("using ")]
    body = "\n".join(line for line in text.splitlines() if not line.startswith("using "))
    return "\n".join(usings) + f"\nnamespace {unit.id}\n{{\n{body}\n}}\n"


def csharp_project(folder, files, startup):
    folder.mkdir(parents=True, exist_ok=True)
    (folder / "app.csproj").write_text(CSPROJ.format(startup=startup), encoding="utf-8")
    for name, text in files.items():
        (folder / name).write_text(text, encoding="utf-8")
    run(["dotnet", "build", "-v", "q", "--nologo", "-o", "out"], cwd=folder)
    return folder / "out" / "app.dll"


def csharp_batch(units, folder, out, attempt=0):
    """Builds and runs C# units together. Returns the units that did not
    build with the others; a failure is retried without the units the errors
    name."""
    files = {f"{u.id}.cs": csharp_wrap(u) for u in units}
    files["RunAll.cs"] = CSHARP_DRIVER
    try:
        dll = csharp_project(folder, files, "RunAll")
    except RuntimeError as error:
        failing = failing_units(units, error, CSHARP_ERROR)
        if failing is None or attempt > 2:
            return units
        rest = [u for u in units if u not in failing]
        return failing + csharp_batch(rest, folder.parent / f"{folder.name}r{attempt}", out,
                                      attempt + 1)
    write_list(units, folder / "units.txt")
    run(["dotnet", str(dll), str(folder / "units.txt"), str(out)])
    read_results(units, out)
    return []


def csharp_alone(unit, folder):
    """A unit built as its own program: top-level statements, or a failed batch."""
    text = unit.path.read_text(encoding="utf-8")
    try:
        if "class Prog" in text:
            call = "Prog.Main();" if unit.entry else "Prog.run();"
            files = {"Prog.cs": text,
                     "Driver.cs": "public class Driver { public static void Main() { " + call + " } }\n"}
            dll = csharp_project(folder, files, "Driver")
        else:
            (folder).mkdir(parents=True, exist_ok=True)
            (folder / "app.csproj").write_text(
                CSPROJ.format(startup="").replace("<StartupObject></StartupObject>", ""),
                encoding="utf-8")
            (folder / "Prog.cs").write_text(text, encoding="utf-8")
            run(["dotnet", "build", "-v", "q", "--nologo", "-o", "out"], cwd=folder)
            dll = folder / "out" / "app.dll"
    except RuntimeError as error:
        unit.error = f"does not compile: {error}"
        return
    try:
        unit.output = run(["dotnet", str(dll)]).replace("\r\n", "\n")
    except RuntimeError as error:
        unit.error = f"threw {error}"


def run_csharp(units, root):
    folder = root / "cs"
    out = folder / "out"
    out.mkdir(parents=True)
    batched = [u for u in units if "class Prog" in u.path.read_text(encoding="utf-8")]
    alone = [u for u in units if u not in batched]
    # dotnet builds are heavy, so fewer batches than for Java.
    chunks = split(batched, max(1, JOBS // 2))
    with ThreadPoolExecutor(JOBS) as pool:
        failed = sum(pool.map(lambda c: csharp_batch(c[1], folder / f"b{c[0]}", out),
                              enumerate(chunks)), [])
        list(pool.map(lambda u: csharp_alone(u, folder / u.id), alone + failed))


def run_typescript(units, root):
    folder = root / "ts"
    out = folder / "out"
    out.mkdir(parents=True)
    (folder / "package.json").write_text('{"type": "module"}\n', encoding="utf-8")
    for unit in units:
        shutil.copy(unit.path, folder / f"{unit.id}.ts")
    (folder / "driver.mjs").write_text(NODE_DRIVER, encoding="utf-8")
    write_list(units, folder / "units.txt")
    run(["node", "driver.mjs", "units.txt", "out"], cwd=folder)
    read_results(units, out)


RUNNERS = {"java": run_java, "csharp": run_csharp, "typescript": run_typescript}


# ---------------------------------------------------------------------------
# The suite
# ---------------------------------------------------------------------------

def main():
    grandc = sys.argv[1]
    programs_dir = Path(sys.argv[2])
    selected = sys.argv[3:]
    programs = [p for p in sorted(programs_dir.iterdir())
                if p.is_dir() and (not selected or p.name in selected)]

    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        units = []

        def unit(path, language, entry):
            made = Unit(f"u{len(units)}", path, language, entry)
            units.append(made)
            return made

        # Sources, translations, then round trips.
        sources, translations, backs = {}, {}, {}
        first, second = [], []
        for program in programs:
            entry = (program / "uses_entry").exists()
            for language, ext in LANGUAGES.items():
                sources[program.name, language] = unit(program / f"Prog.{ext}", language, entry)
                for target, target_ext in LANGUAGES.items():
                    output = root / "work" / program.name / f"{language}_to_{target}.{target_ext}"
                    output.parent.mkdir(parents=True, exist_ok=True)
                    first.append((str(program / f"Prog.{ext}"), target, str(output)))
                    translations[program.name, language, target] = output
        failures = {p.name: [] for p in programs}
        first_results = translate_all(grandc, first, root)
        for (name, language, target), output in translations.items():
            message = first_results[str(output)]
            if message:
                failures[name].append(f"{language} -> {target}: does not translate: {message}")
                translations[name, language, target] = None
                continue
            program = programs_dir / name
            translations[name, language, target] = unit(output, target,
                                                        (program / "uses_entry").exists())
            if target != language:
                back = output.with_name(output.stem + f"_back.{LANGUAGES[language]}")
                second.append((str(output), language, str(back)))
                backs[name, language, target] = back
        second_results = translate_all(grandc, second, root)
        for (name, language, target), back in list(backs.items()):
            message = second_results[str(back)]
            if message:
                failures[name].append(f"{language} -> {target} -> back: does not translate: {message}")
                backs[name, language, target] = None
                continue
            program = programs_dir / name
            backs[name, language, target] = unit(back, language, (program / "uses_entry").exists())

        # Every language's units at once, the languages side by side.
        with ThreadPoolExecutor(len(LANGUAGES)) as pool:
            list(pool.map(lambda lang: RUNNERS[lang]([u for u in units if u.language == lang], root),
                          LANGUAGES))

        def result(u):
            return None if u.error else u.output

        for program in programs:
            name = program.name
            baselines = {}
            for language in LANGUAGES:
                source = sources[name, language]
                if source.error:
                    failures[name].append(f"{language} source does not run: {source.error}")
                else:
                    baselines[language] = source.output
            if not (program / "languages_differ").exists() and len(set(baselines.values())) > 1:
                failures[name].append(f"sources disagree: {baselines}")
            for language, baseline in baselines.items():
                for target in LANGUAGES:
                    pair = f"{language} -> {target}"
                    translated = translations[name, language, target]
                    if translated is None:
                        continue
                    if translated.error:
                        failures[name].append(f"{pair}: {translated.error}")
                        continue
                    if translated.output != baseline:
                        failures[name].append(f"{pair}: output differs\n--- expected\n{baseline}"
                                              f"\n--- got\n{translated.output}")
                        continue
                    back = backs.get((name, language, target))
                    if back is None:
                        continue
                    if back.error:
                        failures[name].append(f"{pair} -> back: {back.error}")
                    elif back.output != baseline:
                        failures[name].append(f"{pair} -> back: output differs\n--- expected\n"
                                              f"{baseline}\n--- got\n{back.output}")

    failed = 0
    for program in programs:
        problems = failures[program.name]
        print(f"{'FAIL' if problems else 'ok  '} {program.name}")
        for problem in problems:
            print("  " + problem.replace("\n", "\n  "))
        failed += bool(problems)
    print(f"{failed} program(s) failed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
