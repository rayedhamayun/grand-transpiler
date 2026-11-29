#!/usr/bin/env python3
"""Differential end-to-end test.

For each program in tests/programs, for each source language, run the source
through a small driver, translate it to every language (including itself), run
each translation the same way, and compare stdout. A translated program must
also survive a round trip back to its source language.

Equivalent versions of a program must agree with each other unless the
program's directory contains a `languages_differ` marker.

Programs run in parallel, E2E_JOBS at a time (by default one per CPU). Each
worker keeps its own C# projects, restored once and then rebuilt with each
program's sources, which avoids most of the cost of `dotnet build`.

usage: run_e2e.py <grandc> <programs-dir> [program ...]
"""

import os
import shutil
import subprocess
import sys
import tempfile
import threading
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path

LANGUAGES = {"java": "java", "csharp": "cs", "typescript": "ts"}

CSPROJ = """<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <OutputType>Exe</OutputType>
    <TargetFramework>net8.0</TargetFramework>
    <Nullable>disable</Nullable>
    <ImplicitUsings>disable</ImplicitUsings>
    <StartupObject>Driver</StartupObject>
    <TreatWarningsAsErrors>false</TreatWarningsAsErrors>
  </PropertyGroup>
</Project>
"""


def run(command, cwd=None, shell=False):
    result = subprocess.run(command, cwd=cwd, shell=shell, capture_output=True,
                            encoding="utf-8", errors="replace")
    if result.returncode != 0:
        raise RuntimeError(f"{command} failed:\n{result.stdout}\n{result.stderr}")
    return result.stdout.replace("\r\n", "\n")


def run_java(work, source, uses_entry):
    shutil.copy(source, work / "Prog.java")
    call = "Prog.main(new String[0]);" if uses_entry else "Prog.run();"
    (work / "Driver.java").write_text(
        "public class Driver { public static void main(String[] a) { " + call + " } }\n")
    run(["javac", "-encoding", "UTF-8", "Prog.java", "Driver.java"], cwd=work)
    return run(["java", "-Dfile.encoding=UTF-8", "-Dstdout.encoding=UTF-8", "Driver"], cwd=work)


# Each worker thread has two C# projects, restored on first use: one whose
# entry point is a Driver class, and one for files of top-level statements.
_worker = threading.local()
_worker_root = None


def csharp_project(with_driver):
    key = "driver" if with_driver else "toplevel"
    projects = getattr(_worker, "projects", None)
    if projects is None:
        projects = _worker.projects = {}
    if key not in projects:
        folder = Path(tempfile.mkdtemp(prefix=f"cs-{key}-", dir=_worker_root))
        (folder / "app.csproj").write_text(
            CSPROJ if with_driver else CSPROJ.replace("<StartupObject>Driver</StartupObject>", ""))
        run(["dotnet", "restore", "-v", "q", "--nologo"], cwd=folder)
        projects[key] = folder
    return projects[key]


def run_csharp(work, source, uses_entry):
    text = source.read_text(encoding="utf-8")
    with_driver = "class Prog" in text
    folder = csharp_project(with_driver)
    (folder / "Prog.cs").write_text(text, encoding="utf-8")
    driver = folder / "Driver.cs"
    if with_driver:
        call = "Prog.Main();" if uses_entry else "Prog.run();"
        driver.write_text("public class Driver { public static void Main() { " + call + " } }\n")
    elif driver.exists():
        driver.unlink()
    run(["dotnet", "build", "--no-restore", "-v", "q", "--nologo", "-o", "out"], cwd=folder)
    prologue = "$OutputEncoding=[Console]::OutputEncoding=[Text.Encoding]::UTF8;"
    return run(["powershell", "-NoProfile", "-Command", prologue + " dotnet out/app.dll"],
               cwd=folder)


def run_typescript(work, source, uses_entry):
    shutil.copy(source, work / "Prog.ts")
    (work / "package.json").write_text('{"type": "module"}\n')
    body = 'import "./Prog.ts";\n' if uses_entry else 'import { run } from "./Prog.ts";\nrun();\n'
    (work / "Driver.ts").write_text(body)
    return run(["node", "Driver.ts"], cwd=work)


RUNNERS = {"java": run_java, "csharp": run_csharp, "typescript": run_typescript}


def translate(grandc, source, language, output):
    command = [grandc, str(source), "--to", language, "-o", str(output), "--class", "Prog"]
    run(command)


class Scratch:
    """Fresh directories under one program's own temporary root."""

    def __init__(self, root):
        self.root = root
        self.count = 0

    def fresh(self):
        self.count += 1
        path = self.root / str(self.count)
        path.mkdir()
        return path


def check_program(grandc, program, root):
    failures = []
    uses_entry = (program / "uses_entry").exists()
    scratch = Scratch(Path(tempfile.mkdtemp(prefix=program.name + "-", dir=root)))
    baselines = {}

    for language, extension in LANGUAGES.items():
        source = program / f"Prog.{extension}"
        try:
            baselines[language] = RUNNERS[language](scratch.fresh(), source, uses_entry)
        except RuntimeError as error:
            failures.append(f"{language} source does not run: {error}")

    if not (program / "languages_differ").exists() and len(set(baselines.values())) > 1:
        failures.append(f"sources disagree: {baselines}")

    for source_language, baseline in baselines.items():
        source = program / f"Prog.{LANGUAGES[source_language]}"
        for target, extension in LANGUAGES.items():
            pair = f"{source_language} -> {target}"
            try:
                work = scratch.fresh()
                output = work / f"out.{extension}"
                translate(grandc, source, target, output)
                got = RUNNERS[target](scratch.fresh(), output, uses_entry)
                if got != baseline:
                    failures.append(f"{pair}: output differs\n--- expected\n{baseline}\n--- got\n{got}")
                    continue
                if target == source_language:
                    continue
                back = work / f"back.{LANGUAGES[source_language]}"
                translate(grandc, output, source_language, back)
                got = RUNNERS[source_language](scratch.fresh(), back, uses_entry)
                if got != baseline:
                    failures.append(f"{pair} -> back: output differs\n--- expected\n{baseline}\n--- got\n{got}")
            except RuntimeError as error:
                failures.append(f"{pair}: {error}")
    return failures


def main():
    global _worker_root
    grandc = sys.argv[1]
    programs = Path(sys.argv[2])
    selected = sys.argv[3:]
    jobs = int(os.environ.get("E2E_JOBS", os.cpu_count() or 1))
    chosen = [p for p in sorted(programs.iterdir())
              if p.is_dir() and (not selected or p.name in selected)]

    results = {}
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        _worker_root = root
        with ThreadPoolExecutor(max_workers=jobs) as pool:
            futures = {pool.submit(check_program, grandc, p, root): p for p in chosen}
            for future in as_completed(futures):
                program = futures[future]
                try:
                    failures = future.result()
                except Exception as error:  # A crash in one program is its failure.
                    failures = [f"the test itself failed: {error!r}"]
                results[program.name] = failures
                print(f"{'FAIL' if failures else 'ok  '} {program.name}", flush=True)

    failed = 0
    for name in sorted(results):
        if results[name]:
            failed += 1
            print(f"FAIL {name}")
            for failure in results[name]:
                print("  " + failure.replace("\n", "\n  "))
    print(f"{failed} program(s) failed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
