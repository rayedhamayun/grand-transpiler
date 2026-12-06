#!/usr/bin/env python3
"""
Grand Transpiler test harness (with performance metrics).

Changes compared to the original version
----------------------------------------
* Every command (transpile / build / run) is measured with perf.py:
  wall time, CPU time and peak memory over the whole process tree.
* When "performance.enabled" is true in config.json, each program execution
  is repeated (warm-up + measured runs) and summarised (median, mean, ...).
* Results now carry per-test-case data (CaseResult) so that they can be
  exported to a spreadsheet by results_store.py / experiment.py.
* test_program() accepts a source_filter so a single source language can be
  tested (needed for "from Java to C#" experiments).
"""

import argparse
import difflib
import json
import shlex
import shutil
import statistics
import subprocess
import sys
import time
import os

from dataclasses import dataclass, field
from pathlib import Path
from typing import Optional

from perf import (
    PerfSummary,
    format_summary,
    psutil_available,
    run_measured,
    summarize,
)


# =========================================================
# RESULTS
# =========================================================

@dataclass
class CaseResult:
    """Outcome of one input (one execution set) of one program."""
    test_name: str
    arguments: list
    status: str                      # PASS | FAIL | RUNTIME_ERROR | SKIPPED
    source_perf: Optional[PerfSummary] = None
    target_perf: Optional[PerfSummary] = None


@dataclass
class TestResult:
    program: str
    source_language: str
    target_language: str

    planned: int = 0                 # number of configured inputs
    total: int = 0                   # inputs actually executed
    passed: int = 0
    failed: int = 0
    skipped: int = 0

    transpile_ok: bool = False
    build_ok: bool = False

    errors: list = field(default_factory=list)
    duration: float = 0.0

    cases: list = field(default_factory=list)

    transpile_s: Optional[float] = None
    source_build_s: Optional[float] = None
    target_build_s: Optional[float] = None

    @property
    def success_rate(self):
        if self.total == 0:
            return 0.0

        return self.passed / self.total * 100

    # ---- performance aggregates (passing cases only) ----

    def _pairs(self):
        for case in self.cases:
            if (
                case.status == "PASS"
                and case.source_perf is not None
                and case.target_perf is not None
            ):
                yield case

    def avg_metric(self, side, getter):
        """Mean of getter(perf) over passing cases. side: source|target."""
        values = []

        for case in self._pairs():
            perf = (
                case.source_perf if side == "source" else case.target_perf
            )
            value = getter(perf)

            if value is not None:
                values.append(value)

        return statistics.fmean(values) if values else None

    def avg_ratio(self, getter):
        """Mean of target/source for getter(perf) over passing cases."""
        ratios = []

        for case in self._pairs():
            s = getter(case.source_perf)
            t = getter(case.target_perf)

            if s is None or t is None or s <= 0:
                continue

            ratios.append(t / s)

        return statistics.fmean(ratios) if ratios else None

    @property
    def avg_runtime_ratio(self):
        return self.avg_ratio(lambda p: p.wall_median)

    @property
    def avg_cpu_ratio(self):
        return self.avg_ratio(lambda p: p.cpu_median)

    @property
    def avg_memory_ratio(self):
        return self.avg_ratio(lambda p: p.mem_peak_mb)


@dataclass
class Oracle:
    """Everything learned from running a canonical implementation."""
    expected: dict = field(default_factory=dict)   # index -> stdout | None
    perf: dict = field(default_factory=dict)       # index -> PerfSummary
    build_s: Optional[float] = None


# =========================================================
# CONFIGURATION
# =========================================================

def load_config(config_path):
    with open(config_path, "r", encoding="utf-8") as f:
        config = json.load(f)

    required = [
        "transpiler",
        "languages",
        "language_commands",
        "programs"
    ]

    for key in required:
        if key not in config:
            raise ValueError(
                f"Missing configuration key: '{key}'"
            )

    if not isinstance(config["languages"], list):
        raise ValueError("'languages' must be an array")

    if not isinstance(config["programs"], dict):
        raise ValueError("'programs' must be an object")

    config["_base_dir"] = str(config_path.parent)

    return config


BACKENDS = ("grand", "llm")


def transpiler_backend(config):
    """'grand' (grandc, the default) or 'llm' (Claude, see llm_transpile)."""
    backend = config.get("transpiler_backend", "grand")

    if backend not in BACKENDS:
        raise ValueError(
            f"transpiler_backend must be one of {', '.join(BACKENDS)}, "
            f"not '{backend}'"
        )

    return backend


def apply_backend_overrides(config, backend=None, model=None, effort=None):
    """Command-line --backend / --llm-model / --llm-effort."""
    if backend is not None:
        config["transpiler_backend"] = backend

    llm = config.setdefault("llm", {})

    if model is not None:
        llm["model"] = model

    if effort is not None:
        llm["effort"] = effort


def describe_backend(config):
    """Label stored with each experiment, e.g. 'grandc' or 'llm <model>'."""
    if transpiler_backend(config) == "llm":
        import llm_transpile
        return llm_transpile.describe(config)

    if "--llm-pass" in config["transpiler"]["command"]:
        return "grandc + llm-pass"

    return "grandc"


def resolve_path(base_dir, path):
    path = Path(path)

    if not path.is_absolute():
        path = base_dir / path

    return path.resolve()


def get_language_config(config, language):
    commands = config.get("language_commands", {})

    if language not in commands:
        raise ValueError(
            f"No execution configuration for '{language}'"
        )

    return commands[language]


def perf_settings(config):
    """
    Performance measurement settings.

    "performance": {
        "enabled": true,
        "warmup_runs": 1,       # executions discarded before timing
        "measured_runs": 5,     # executions that are timed
        "sample_interval": 0.01 # seconds between CPU/memory samples
    }

    If the section is missing, measurement is disabled and every test
    input is executed exactly once (the original behaviour).
    """

    section = config.get("performance", {})

    return {
        "enabled": bool(section.get("enabled", False)),
        "warmup_runs": max(0, int(section.get("warmup_runs", 1))),
        "measured_runs": max(1, int(section.get("measured_runs", 5))),
        "sample_interval": float(section.get("sample_interval", 0.01)),
    }


# =========================================================
# COMMAND EXECUTION
# =========================================================

def expand_command(command, variables):
    """
    Expand placeholders in a command.

    Commands are executed as argument arrays rather than
    through a shell.
    """

    if isinstance(command, str):
        command = shlex.split(command)

    expanded = [str(a).format_map(variables) for a in command]

    exe = shutil.which(expanded[0])
    if exe:
        expanded[0] = exe
    return expanded


def execute_command(
    command,
    variables,
    cwd=None,
    arguments=None,
    stdin=None,
    timeout=30,
    sample_interval=0.01,
    env=None
):
    """
    Execute and measure a command.

    Arguments are appended individually, without shell
    interpretation.

    Returns a perf.RunOutcome (returncode, stdout, stderr, sample).
    """

    expanded = expand_command(command, variables)

    if arguments:
        expanded.extend(str(arg) for arg in arguments)

    if shutil.which(expanded[0]) is None and not Path(expanded[0]).is_file():
        raise FileNotFoundError(
            f"Executable '{expanded[0]}' was not found on PATH. "
            f"Is it installed, and is it available in this terminal?"
        )

    return run_measured(
        expanded,
        cwd=cwd,
        stdin=stdin,
        timeout=timeout,
        sample_interval=sample_interval,
        env=env
    )


def resolve_executable(name, base_dir):
    """
    Relative paths such as ../grand-transpiler are resolved against the
    config file's folder (not the current working directory).
    """
    if ("/" in name or "\\" in name) and not Path(name).is_absolute():
        candidate = str((Path(base_dir) / name).resolve())
        return shutil.which(candidate) or candidate

    return name


def preflight(config, languages):
    """
    Check that every executable needed for the given languages (and the
    transpiler) exists.  Returns a list of problem descriptions.
    """
    problems = []

    def check(label, command):
        if not command:
            return

        first = command if isinstance(command, str) else command[0]
        first = shlex.split(first)[0] if isinstance(command, str) else first

        if "{" in first:
            return  # placeholder, cannot check

        exe = resolve_executable(first, config["_base_dir"])

        if shutil.which(exe) is None and not Path(exe).is_file():
            problems.append(f"{label}: '{first}' not found")

    if transpiler_backend(config) == "llm":
        import llm_transpile
        problems.extend(llm_transpile.preflight(config))
    else:
        check("transpiler", config["transpiler"]["command"])

    for language in languages:
        lang = config["language_commands"].get(language)

        if lang is None:
            problems.append(f"{language}: no entry in language_commands")
            continue

        check(f"{language} build", lang.get("build"))
        check(f"{language} run", lang.get("run"))

    if "typescript" in languages:
        run = config["language_commands"].get("typescript", {}).get("run")

        if run and run[0] == "node" and shutil.which("node"):
            try:
                out = subprocess.run(
                    ["node", "--version"], capture_output=True,
                    text=True, timeout=10
                ).stdout.strip().lstrip("v")
                major, minor = (int(x) for x in out.split(".")[:2])

                supported = (
                    (major, minor) >= (22, 18)
                    and not (major == 23 and minor < 6)
                )

                if not supported:
                    problems.append(
                        f"node v{out} is too old to run .ts files "
                        f"directly (needs 22.18+, or 23.6+)"
                    )
            except Exception:
                pass

    return problems


def print_command_error(description, result):
    print(f"    ERROR: {description}")

    if result.stdout.strip():
        print("    stdout:")
        print(result.stdout.rstrip())

    if result.stderr.strip():
        print("    stderr:")
        print(result.stderr.rstrip())


# =========================================================
# VARIABLES AND OUTPUT NORMALIZATION
# =========================================================

def get_variables(
    program,
    language,
    source,
    output_dir,
    project_dir,
    class_name=None
):
    return {
        "program": program,
        "language": language,
        "source": str(source),
        "source_name": Path(source).name,
        "output_dir": str(output_dir),
        "project_dir": str(project_dir),
        "class_name": class_name or Path(source).stem
    }


def normalize_output(output, config):
    """
    Normalize output before comparing it.

    Defaults to normalizing line endings only.
    """

    comparison = config.get("comparison", {})

    if comparison.get("normalize_line_endings", True):
        output = output.replace("\r\n", "\n")
        output = output.replace("\r", "\n")

    if comparison.get("strip_trailing_whitespace", False):
        output = "\n".join(
            line.rstrip()
            for line in output.split("\n")
        )

    if comparison.get("strip_outer_whitespace", False):
        output = output.strip()

    return output


# =========================================================
# WORKSPACES
# =========================================================

def prepare_workspace(
    config,
    language,
    workspace,
    class_name,
    function,
    module
):
    """
    Fill a directory with the language's driver and the
    generated entry point that calls the function under test.

    Programs contain only their functions, so the same entry
    point works for canonical and transpiled code.
    """

    base_dir = Path(config["_base_dir"])
    lang_config = get_language_config(config, language)

    workspace.mkdir(parents=True, exist_ok=True)

    for name, template in lang_config.get("workspace", {}).items():
        text = resolve_path(base_dir, template).read_text(
            encoding="utf-8"
        )

        text = text.replace("{{class_name}}", class_name)
        text = text.replace("{{function}}", function)
        text = text.replace("{{module}}", module)

        (workspace / name).write_text(text, encoding="utf-8")


def clean_directory(path):
    if path.exists():
        shutil.rmtree(path)


# =========================================================
# BUILD AND EXECUTION
# =========================================================

def build_implementation(
    config,
    program,
    language,
    source,
    output_dir,
    project_dir,
    class_name=None
):
    """
    Run the configured build command.

    A null build command means compilation is not required
    or is handled by the run command.

    Returns:
        (success, sample) where sample is a perf.Sample of the build
        (None when there is no build step).
    """

    lang_config = get_language_config(config, language)

    build_command = lang_config.get("build")

    if not build_command:
        return True, None

    variables = get_variables(
        program,
        language,
        source,
        output_dir,
        project_dir,
        class_name
    )

    try:
        result = execute_command(
            build_command,
            variables,
            cwd=project_dir,
            timeout=config.get("build_timeout", 120),
            sample_interval=perf_settings(config)["sample_interval"]
        )

        if result.returncode != 0:
            print_command_error("Compilation failed", result)
            return False, None

        return True, result.sample

    except subprocess.TimeoutExpired:
        print("    ERROR: Compilation timed out.")
        return False, None

    except Exception as e:
        print(f"    ERROR: Build failed: {e}")
        return False, None


def run_implementation(
    config,
    program,
    language,
    source,
    output_dir,
    project_dir,
    arguments,
    class_name=None
):
    """
    Execute a program using command-line arguments.

    Each element in the input array becomes one argument.

    Example:
        ["3", "5", "6"]

    Executes:
        command source 3 5 6

    When performance measurement is enabled the program is executed
    warmup_runs + measured_runs times.  The first execution provides the
    stdout used for correctness checking; the last measured_runs
    executions provide the performance statistics.

    Returns:
        (success, stdout, error_message, perf_summary_or_None)
    """

    lang_config = get_language_config(config, language)

    run_command = lang_config.get("run")

    if not run_command:
        return False, "", "Missing run command", None

    variables = get_variables(
        program,
        language,
        source,
        output_dir,
        project_dir,
        class_name
    )

    settings = perf_settings(config)

    if settings["enabled"]:
        total_runs = settings["warmup_runs"] + settings["measured_runs"]
    else:
        total_runs = 1

    samples = []
    first_stdout = ""

    try:
        for run_index in range(total_runs):

            result = execute_command(
                run_command,
                variables,
                cwd=project_dir,
                arguments=arguments,
                timeout=config.get("execution_timeout", 30),
                sample_interval=settings["sample_interval"]
            )

            if result.returncode != 0:
                return (
                    False,
                    result.stdout,
                    result.stderr or f"Exit code: {result.returncode}",
                    None
                )

            if run_index == 0:
                first_stdout = result.stdout

            if (
                settings["enabled"]
                and run_index >= settings["warmup_runs"]
            ):
                samples.append(result.sample)

        return True, first_stdout, "", summarize(samples)

    except subprocess.TimeoutExpired:
        return False, "", "Execution timed out", None

    except Exception as e:
        return False, "", str(e), None


# =========================================================
# TRANSPILATION
# =========================================================

def transpile(
    config,
    program,
    source_language,
    target_language,
    source_file,
    output_file,
    class_name,
    function=None,
    source_class_name=None
):
    """
    Invoke grand-transpiler, or Claude when the backend is "llm".

    Supported placeholders:
        {program}
        {source_language}
        {target_language}
        {input}
        {output}
        {class_name}

    Directories in the optional transpiler "path" setting are
    added to PATH for libraries the transpiler needs.

    Returns:
        (success, wall_seconds)
    """

    if transpiler_backend(config) == "llm":
        return _transpile_llm(
            config, source_language, target_language, source_file,
            output_file, class_name, function, source_class_name
        )

    base_dir = Path(config["_base_dir"])

    command = list(config["transpiler"]["command"])
    command[0] = str(resolve_path(base_dir, command[0]))

    env = dict(os.environ)
    env["PATH"] = os.pathsep.join(
        config["transpiler"].get("path", []) + [env.get("PATH", "")]
    )

    variables = {
        "program": program,
        "source_language": source_language,
        "target_language": target_language,
        "input": str(source_file),
        "output": str(output_file),
        "class_name": class_name
    }

    try:
        result = execute_command(
            command,
            variables,
            cwd=base_dir,
            timeout=config.get("transpilation_timeout", 120),
            sample_interval=perf_settings(config)["sample_interval"],
            env=env
        )

        seconds = result.sample.wall_s

        if result.returncode != 0:
            print_command_error("Transpilation failed", result)
            return False, seconds

        if not output_file.is_file():
            print(
                f"    ERROR: Transpiler did not create "
                f"'{output_file}'"
            )
            return False, seconds

        return True, seconds

    except subprocess.TimeoutExpired:
        print("    ERROR: Transpilation timed out.")
        return False, None

    except Exception as e:
        print(f"    ERROR: Could not invoke transpiler: {e}")
        return False, None


def _transpile_llm(config, source_language, target_language, source_file,
                   output_file, class_name, function, source_class_name):
    """Translate with Claude. Returns (success, wall_seconds)."""
    import llm_transpile

    started = time.perf_counter()

    try:
        detail = llm_transpile.transpile(
            config, source_language, target_language, source_file,
            output_file, class_name, function, source_class_name
        )
    except Exception as e:
        print(f"    ERROR: LLM transpilation failed: {e}")
        return False, time.perf_counter() - started

    seconds = time.perf_counter() - started
    print(f"    LLM: {detail}, {seconds:.1f} s")
    return True, seconds


# =========================================================
# INPUT VALIDATION
# =========================================================

def validate_inputs(program, inputs):
    """
    Validate the nested input structure.

    Each nested array represents one independent execution.
    """

    if not isinstance(inputs, list):
        raise ValueError(
            f"Inputs for '{program}' must be an array"
        )

    for index, test_case in enumerate(inputs):

        if not isinstance(test_case, list):
            raise ValueError(
                f"Input {index + 1} for '{program}' "
                f"must be an array"
            )

        for argument in test_case:
            if not isinstance(argument, str):
                raise ValueError(
                    f"Every argument in input {index + 1} "
                    f"for '{program}' must be a string"
                )

    return inputs


# =========================================================
# CANONICAL IMPLEMENTATION / EXPECTED OUTPUTS
# =========================================================

def generate_expected_outputs(
    config,
    program,
    source_language,
    source_file,
    inputs,
    expected_dir,
    workspace,
    function,
    class_name
):
    """
    Execute the canonical implementation for every input.

    Each canonical implementation gets its own independent
    expected output directory.

    Returns:
        An Oracle (expected stdout + performance of the canonical
        implementation per test index), or None if the canonical
        implementation cannot build.
    """

    print(
        f"\n  Generating expected outputs "
        f"({source_language})"
    )

    expected_dir.mkdir(parents=True, exist_ok=True)

    clean_directory(workspace)

    extension = get_language_config(
        config, source_language
    )["extension"]

    # A class name means the file must be named after it.
    declares_class = source_language in config["programs"][
        program
    ].get("class_names", {})

    workspace_source = workspace / (
        class_name + extension
        if declares_class
        else source_file.name
    )

    prepare_workspace(
        config,
        source_language,
        workspace,
        class_name,
        function,
        workspace_source.stem
    )

    shutil.copy(source_file, workspace_source)

    project_dir = workspace.resolve()

    build_ok, build_sample = build_implementation(
        config,
        program,
        source_language,
        workspace_source,
        expected_dir,
        project_dir,
        class_name
    )

    if not build_ok:
        print("  Canonical implementation could not be built.")
        return None

    oracle = Oracle(
        build_s=build_sample.wall_s if build_sample else None
    )

    for index, arguments in enumerate(inputs, start=1):

        test_name = f"test_{index:03d}"

        print(f"    {test_name}: ", end="", flush=True)

        success, output, error, perf = run_implementation(
            config,
            program,
            source_language,
            workspace_source,
            expected_dir,
            project_dir,
            arguments,
            class_name
        )

        if not success:
            print("ORACLE FAILURE")
            print(f"      {error}")

            oracle.expected[index] = None
            continue

        expected_file = expected_dir / f"{test_name}.out"

        expected_file.write_text(
            output,
            encoding="utf-8"
        )

        oracle.expected[index] = output
        oracle.perf[index] = perf

        suffix = f"  [{format_summary(perf)}]" if perf else ""
        print(f"PASS{suffix}")

    if any(value is None for value in oracle.expected.values()):
        print(
            "  WARNING: Some canonical executions failed. "
            "Those test cases will be skipped for this source."
        )

    return oracle


# =========================================================
# OUTPUT COMPARISON
# =========================================================

def save_output_diff(
    expected,
    actual,
    expected_file,
    actual_file,
    diff_file
):
    """
    Save expected output, actual output and a unified diff.
    """

    expected_file.write_text(expected, encoding="utf-8")
    actual_file.write_text(actual, encoding="utf-8")

    diff = difflib.unified_diff(
        expected.splitlines(keepends=True),
        actual.splitlines(keepends=True),
        fromfile="expected",
        tofile="actual"
    )

    diff_file.write_text(
        "".join(diff),
        encoding="utf-8"
    )


# =========================================================
# TARGET TESTING
# =========================================================

def test_target(
    config,
    program,
    source_language,
    target_language,
    generated_source,
    inputs,
    oracle,
    output_dir,
    class_name=None
):
    """
    Build a generated implementation and compare every
    execution against the corresponding canonical output.
    Performance of both implementations is recorded per test case.
    """

    result = TestResult(
        program=program,
        source_language=source_language,
        target_language=target_language,
        planned=len(inputs),
        source_build_s=oracle.build_s
    )

    start_time = time.time()

    print(
        f"\n  Testing {source_language} -> {target_language}"
    )

    project_dir = output_dir.resolve()

    build_ok, build_sample = build_implementation(
        config,
        program,
        target_language,
        generated_source,
        output_dir,
        project_dir,
        class_name
    )

    if not build_ok:
        result.errors.append("Compilation failed")
        result.duration = time.time() - start_time
        return result

    result.build_ok = True
    result.target_build_s = build_sample.wall_s if build_sample else None

    for index, arguments in enumerate(inputs, start=1):

        test_name = f"test_{index:03d}"

        expected_output = oracle.expected.get(index)

        case = CaseResult(
            test_name=test_name,
            arguments=list(arguments),
            status="SKIPPED",
            source_perf=oracle.perf.get(index)
        )
        result.cases.append(case)

        if expected_output is None:
            print(f"    {test_name}: SKIPPED (oracle failure)")
            result.skipped += 1
            continue

        print(f"    {test_name}: ", end="", flush=True)

        success, actual_output, error, perf = run_implementation(
            config,
            program,
            target_language,
            generated_source,
            output_dir,
            project_dir,
            arguments,
            class_name
        )

        result.total += 1
        case.target_perf = perf

        if not success:
            print("RUNTIME ERROR")
            case.status = "RUNTIME_ERROR"
            result.failed += 1
            result.errors.append(
                f"{test_name}: Runtime error: {error}"
            )
            continue

        expected_normalized = normalize_output(
            expected_output, config
        )

        actual_normalized = normalize_output(
            actual_output, config
        )

        if actual_normalized == expected_normalized:
            case.status = "PASS"
            result.passed += 1

            src = format_summary(case.source_perf)
            tgt = format_summary(perf)

            if src and tgt:
                print(f"PASS  [src: {src} | tgt: {tgt}]")
            else:
                print("PASS")

        else:
            print("FAIL (output mismatch)")
            case.status = "FAIL"
            result.failed += 1

            result.errors.append(
                f"{test_name}: Output mismatch"
            )

            mismatch_dir = output_dir / "mismatches"
            mismatch_dir.mkdir(parents=True, exist_ok=True)

            save_output_diff(
                expected_normalized,
                actual_normalized,
                mismatch_dir / f"{test_name}.expected.out",
                mismatch_dir / f"{test_name}.actual.out",
                mismatch_dir / f"{test_name}.diff"
            )

    result.duration = time.time() - start_time

    return result


# =========================================================
# PROGRAM ORCHESTRATION
# =========================================================

def test_program(
    config,
    program_name,
    program_config,
    target_filter=None,
    source_filter=None
):
    """
    Test all canonical implementations of a program.

    Each canonical implementation is tested independently
    against every other registered target language.

    source_filter / target_filter restrict the language pairs.
    """

    print("\n" + "=" * 70)
    print(f"PROGRAM: {program_name}")
    print("=" * 70)

    base_dir = Path(config["_base_dir"])

    inputs = validate_inputs(
        program_name,
        program_config.get("inputs", [])
    )

    if not inputs:
        print("  No test inputs configured.")
        return []

    implementations = program_config.get(
        "files", {}
    )

    if not implementations:
        print("  No canonical implementations configured.")
        return []

    output_root = resolve_path(
        base_dir,
        program_config["outputs"]
    )

    planned = len(inputs)

    results = []

    # Process each canonical implementation independently.
    for source_language, source_path in implementations.items():

        if source_filter is not None and source_language != source_filter:
            continue

        print("\n" + "-" * 70)
        print(f"CANONICAL SOURCE: {source_language}")
        print("-" * 70)

        if source_language not in config["languages"]:
            print(
                f"  ERROR: {source_language} is not registered "
                f"in the languages list."
            )
            continue

        source_file = resolve_path(base_dir, source_path)

        if not source_file.is_file():
            print(f"  ERROR: Source file not found: {source_file}")
            continue

        source_output_dir = output_root / source_language

        expected_dir = source_output_dir / "expected"

        source_class_name = program_config.get(
            "class_names", {}
        ).get(
            source_language,
            source_file.stem
        )

        function = program_config.get("entry", {}).get(
            source_language
        )

        if not function:
            print(
                f"  ERROR: No entry function for "
                f"{source_language}."
            )
            continue

        # Generate expected outputs using THIS canonical source.
        oracle = generate_expected_outputs(
            config,
            program_name,
            source_language,
            source_file,
            inputs,
            expected_dir,
            source_output_dir / "canonical",
            function,
            source_class_name
        )

        # If the canonical source cannot build, record failures
        # for its target pairs and continue with other sources.
        if oracle is None:

            for target_language in config["languages"]:

                if target_language == source_language:
                    continue

                if (
                    target_filter is not None
                    and target_language != target_filter
                ):
                    continue

                results.append(TestResult(
                    program=program_name,
                    source_language=source_language,
                    target_language=target_language,
                    planned=planned,
                    errors=["Canonical implementation failed to build"]
                ))

            continue

        # Transpile into every other registered language.
        for target_language in config["languages"]:

            if target_language == source_language:
                continue

            if (
                target_filter is not None
                and target_language != target_filter
            ):
                continue

            target_settings = get_language_config(
                config, target_language
            )

            extension = target_settings["extension"]

            filename = program_config.get(
                "filenames", {}
            ).get(
                target_language,
                target_settings.get(
                    "generated_name", program_name
                ) + extension
            )

            class_name = Path(filename).stem

            target_dir = source_output_dir / target_language

            clean_directory(target_dir)

            prepare_workspace(
                config,
                target_language,
                target_dir,
                class_name,
                function,
                class_name
            )

            output_file = target_dir / filename

            print(
                f"\n  Transpiling "
                f"{source_language} -> {target_language}"
            )

            transpile_success, transpile_seconds = transpile(
                config,
                program_name,
                source_language,
                target_language,
                source_file,
                output_file,
                class_name,
                function,
                source_class_name
            )

            if not transpile_success:
                results.append(TestResult(
                    program=program_name,
                    source_language=source_language,
                    target_language=target_language,
                    planned=planned,
                    transpile_s=transpile_seconds,
                    errors=["Transpilation failed"]
                ))
                continue

            result = test_target(
                config,
                program_name,
                source_language,
                target_language,
                output_file,
                inputs,
                oracle,
                target_dir,
                class_name
            )

            result.transpile_ok = True
            result.transpile_s = transpile_seconds

            results.append(result)

    return results


# =========================================================
# SUMMARY
# =========================================================

def print_summary(results):

    print("\n")
    print("=" * 105)
    print("FINAL TEST SUMMARY")
    print("=" * 105)

    if not results:
        print("No transpilation pairs were tested.")
        return

    print(
        f"{'PROGRAM':<18}"
        f"{'PAIR':<28}"
        f"{'INPUTS':>8}"
        f"{'PASSED':>9}"
        f"{'FAILED':>9}"
        f"{'SKIPPED':>9}"
        f"{'SUCCESS':>10}"
    )

    print("-" * 105)

    total_passed = 0
    total_failed = 0
    total_skipped = 0
    total_attempted = 0

    for result in results:

        pair = (
            f"{result.source_language} -> "
            f"{result.target_language}"
        )

        success_rate = (
            f"{result.success_rate:.1f}%"
            if result.total > 0
            else "N/A"
        )

        print(
            f"{result.program:<18}"
            f"{pair:<28}"
            f"{result.total:>8}"
            f"{result.passed:>9}"
            f"{result.failed:>9}"
            f"{result.skipped:>9}"
            f"{success_rate:>10}"
        )

        total_passed += result.passed
        total_failed += result.failed
        total_skipped += result.skipped
        total_attempted += result.total

    print("-" * 105)

    total_rate = (
        total_passed / total_attempted * 100
        if total_attempted else 0
    )

    print(
        f"{'TOTAL':<46}"
        f"{total_attempted:>8}"
        f"{total_passed:>9}"
        f"{total_failed:>9}"
        f"{total_skipped:>9}"
        f"{total_rate:>9.1f}%"
    )

    print("=" * 105)

    failures = [
        result for result in results
        if result.errors
    ]

    if failures:
        print("\nFAILURE DETAILS")

        for result in failures:

            print(
                f"\n  {result.program}: "
                f"{result.source_language} -> "
                f"{result.target_language}"
            )

            for error in result.errors:
                print(f"    - {error}")

    print()


def _fmt(value, spec):
    return format(value, spec) if value is not None else "n/a"


def print_perf_summary(results):
    """
    Performance comparison of canonical (source) vs generated (target)
    code.  Ratios are target / source: 1.00 = identical, 2.00 = the
    transpiled program is twice as slow / uses twice the memory.
    """

    measured = [r for r in results if r.avg_runtime_ratio is not None]

    if not measured:
        return

    width = 112

    print("=" * width)
    print("PERFORMANCE SUMMARY  (ratio = target / source, passing tests only)")
    print("=" * width)

    print(
        f"{'PROGRAM':<18}"
        f"{'PAIR':<26}"
        f"{'SRC ms':>10}"
        f"{'TGT ms':>10}"
        f"{'TIME x':>9}"
        f"{'SRC MB':>10}"
        f"{'TGT MB':>10}"
        f"{'MEM x':>9}"
        f"{'CPU x':>9}"
    )

    print("-" * width)

    for r in measured:

        pair = f"{r.source_language} -> {r.target_language}"

        src_ms = r.avg_metric("source", lambda p: p.wall_median * 1000)
        tgt_ms = r.avg_metric("target", lambda p: p.wall_median * 1000)
        src_mb = r.avg_metric("source", lambda p: p.mem_peak_mb)
        tgt_mb = r.avg_metric("target", lambda p: p.mem_peak_mb)

        print(
            f"{r.program:<18}"
            f"{pair:<26}"
            f"{_fmt(src_ms, '.1f'):>10}"
            f"{_fmt(tgt_ms, '.1f'):>10}"
            f"{_fmt(r.avg_runtime_ratio, '.2f'):>9}"
            f"{_fmt(src_mb, '.1f'):>10}"
            f"{_fmt(tgt_mb, '.1f'):>10}"
            f"{_fmt(r.avg_memory_ratio, '.2f'):>9}"
            f"{_fmt(r.avg_cpu_ratio, '.2f'):>9}"
        )

    print("=" * width)
    print()


# =========================================================
# COMMAND LINE INTERFACE
# =========================================================

def print_llm_usage(config):
    if transpiler_backend(config) == "llm":
        import llm_transpile
        print()
        print(f"LLM usage: {llm_transpile.USAGE.describe()}")


def apply_performance_overrides(config, enabled=None, runs=None):
    section = config.setdefault("performance", {})

    if enabled is not None:
        section["enabled"] = enabled

    if runs is not None:
        section["measured_runs"] = runs


def add_backend_arguments(parser):
    parser.add_argument(
        "--backend",
        choices=BACKENDS,
        help="Translate with grandc (grand) or with Claude (llm). "
             "Default: config transpiler_backend, else grand."
    )

    parser.add_argument(
        "--llm-model",
        help="Claude model for --backend llm (default: config llm.model, "
             "else claude-opus-5-5)."
    )

    parser.add_argument(
        "--llm-effort",
        choices=["low", "medium", "high", "xhigh", "max"],
        help="Effort for --backend llm (default: config llm.effort, "
             "else high)."
    )


def main():

    parser = argparse.ArgumentParser(
        description=(
            "Test grand-transpiler against multiple "
            "canonical implementations."
        )
    )

    parser.add_argument(
        "program",
        nargs="?",
        help="Program to test. Omit to test all programs."
    )

    parser.add_argument(
        "target",
        nargs="?",
        help="Optional target language."
    )

    parser.add_argument(
        "--source",
        help="Only use this language as the canonical source."
    )

    parser.add_argument(
        "--config",
        default="config.json",
        help="Configuration file (default: config.json)"
    )

    parser.add_argument(
        "--no-perf",
        action="store_true",
        help="Disable performance measurement (run each input once)."
    )

    parser.add_argument(
        "--runs",
        type=int,
        help="Number of measured runs per input (overrides config)."
    )

    add_backend_arguments(parser)

    args = parser.parse_args()

    config_path = Path(args.config).resolve()

    try:
        config = load_config(config_path)

    except Exception as e:
        print(f"Configuration error: {e}")
        return 2

    apply_performance_overrides(
        config,
        enabled=False if args.no_perf else None,
        runs=args.runs
    )

    apply_backend_overrides(
        config, args.backend, args.llm_model, args.llm_effort
    )

    programs = config["programs"]
    languages = config["languages"]

    if args.program and args.program not in programs:
        print(f"Unknown program: {args.program}")
        print("Available programs:", ", ".join(programs))
        return 2

    if args.target and args.target not in languages:
        print(f"Unknown target language: {args.target}")
        print("Available languages:", ", ".join(languages))
        return 2

    if args.source and args.source not in languages:
        print(f"Unknown source language: {args.source}")
        print("Available languages:", ", ".join(languages))
        return 2

    if perf_settings(config)["enabled"] and not psutil_available():
        print(
            "NOTE: psutil is not installed - only wall-clock time will be "
            "measured. Install it with: pip install psutil"
        )

    selected_programs = (
        [args.program]
        if args.program
        else list(programs.keys())
    )

    all_results = []

    print("=" * 70)
    print("GRAND TRANSPILER TEST HARNESS")
    print(f"  transpiler: {describe_backend(config)}")
    print("=" * 70)

    for program_name in selected_programs:

        try:
            results = test_program(
                config,
                program_name,
                programs[program_name],
                args.target,
                args.source
            )

            all_results.extend(results)

        except Exception as e:
            print(
                f"\nERROR while testing {program_name}: {e}"
            )

    print_summary(all_results)
    print_perf_summary(all_results)
    print_llm_usage(config)

    failed = any(
        result.errors or result.failed > 0
        for result in all_results
    )

    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())