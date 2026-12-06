#!/usr/bin/env python3
"""
experiment.py - run a transpilation experiment and store the results in a
spreadsheet.

Examples
--------
    python experiment.py run experiment all programs from Java to C#
    python experiment.py all programs from java to typescript
    python experiment.py fibonacci from c# to java --note "after loop fix"
    python experiment.py from java to all            # every other language
    python experiment.py --from java --to c# --program fizzbuzz
    python experiment.py all programs from java to all --backend llm

Language names are case-insensitive; "cs" / "csharp" mean C#, "ts" means
TypeScript.  Everything after the language names is optional.

Options
-------
    --config PATH     config file (default: config.json next to this script)
    --output PATH     spreadsheet (default: config "experiments.spreadsheet",
                      else experiments/experiments.xlsx)
    --runs N          measured runs per input (default: from config)
    --note TEXT       free-text label stored with the experiment
    --open            open the spreadsheet afterwards
    --no-sheet        do not write the Excel file
    --gsheet          also write to Google Sheets (see "google_sheets" in
                      config.json; enabled automatically if "enabled": true)
    --no-gsheet       never write to Google Sheets for this run
    --backend B       grand (grandc, default) or llm (Claude translates each
                      program; see llm_transpile.py and "llm" in config.json)
    --llm-model ID    Claude model for --backend llm
    --llm-effort E    low | medium | high | xhigh | max for --backend llm

Experiment IDs start with "exp-" for grandc runs and "llm-" for LLM runs, so
the dashboard's experiment filter can take "exp-*" or "llm-*" to compare them.
"""

import argparse
import os
import platform
import re
import subprocess
import sys
from datetime import datetime
from pathlib import Path

import importlib.util


def _load_harness():
    """
    Load test.py by file path.  (A module called plain `test` would clash
    with Python's own `test` package.)
    """
    path = Path(__file__).with_name("test.py")
    spec = importlib.util.spec_from_file_location("grand_harness", path)
    module = importlib.util.module_from_spec(spec)
    sys.modules["grand_harness"] = module
    spec.loader.exec_module(module)
    return module


harness = _load_harness()
from perf import psutil_available

try:
    import psutil
except ImportError:  # pragma: no cover
    psutil = None


LANGUAGE_ALIASES = {
    "c#": "cs", "cs": "cs", "csharp": "cs", "c-sharp": "cs",
    "ts": "typescript", "typescript": "typescript",
    "java": "java",
}

ALL_WORDS = {"all", "any", "*"}

PHRASE = re.compile(
    r"""^\s*
        (?:run\s+)?(?:experiment\s+)?
        (?:(?:all\s+programs?)|(?:program\s+)?(?P<program>\S+?))?
        \s*from\s+(?P<source>\S+)\s+to\s+(?P<target>\S+)
        \s*$""",
    re.IGNORECASE | re.VERBOSE,
)


# =========================================================
# ARGUMENT RESOLUTION
# =========================================================

def resolve_language(name, languages):
    """Map user input (any case / alias) to a configured language."""
    if name is None or name.lower() in ALL_WORDS:
        return None  # None = all

    key = name.lower()
    key = LANGUAGE_ALIASES.get(key, key)

    for language in languages:
        if language.lower() == key:
            return language

    raise ValueError(
        f"Unknown language '{name}'. "
        f"Available: {', '.join(languages)}"
    )


def resolve_program(name, programs):
    if name is None or name.lower() in ALL_WORDS:
        return None  # None = all

    for program in programs:
        if program.lower() == name.lower():
            return program

    raise ValueError(
        f"Unknown program '{name}'. Available: {', '.join(programs)}"
    )


def parse_request(args):
    """Returns (program_text, source_text, target_text)."""

    if args.src or args.dst:
        if not (args.src and args.dst):
            raise ValueError("Use --from and --to together.")
        return args.program, args.src, args.dst

    phrase = " ".join(args.words).strip()

    if not phrase:
        raise ValueError(
            "Say what to run, e.g.:\n"
            "  python experiment.py run experiment all programs "
            "from Java to C#"
        )

    match = PHRASE.match(phrase)

    if not match:
        raise ValueError(
            f"Could not understand: '{phrase}'.\n"
            "Expected: [run experiment] [all programs | <program>] "
            "from <language> to <language>"
        )

    return (
        match.group("program") or args.program,
        match.group("source"),
        match.group("target"),
    )


# =========================================================
# ENVIRONMENT INFO (stored with each experiment)
# =========================================================

def git_commit(cwd):
    try:
        out = subprocess.run(
            ["git", "rev-parse", "--short", "HEAD"],
            cwd=cwd, capture_output=True, text=True, timeout=10
        )
        return out.stdout.strip() if out.returncode == 0 else ""
    except Exception:
        return ""


def host_description():
    parts = [f"{platform.system()} {platform.release()}",
             f"{os.cpu_count()} CPUs"]

    if psutil is not None:
        parts.append(f"{psutil.virtual_memory().total / 2**30:.0f} GB RAM")

    return ", ".join(parts)


# =========================================================
# MAIN
# =========================================================

def main():
    parser = argparse.ArgumentParser(
        description="Run a transpilation experiment and log it to a "
                    "spreadsheet.",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog=__doc__.split("Examples", 1)[1].join(["Examples", ""]),
    )

    parser.add_argument("words", nargs="*",
                        help='e.g. run experiment all programs from Java to C#')
    parser.add_argument("--from", dest="src", help="source language")
    parser.add_argument("--to", dest="dst", help="target language (or all)")
    parser.add_argument("--program", help="program name (default: all)")
    default_config = Path(__file__).parent / "config.json"
    if not default_config.exists():
        alt = Path(__file__).parent / "testConfig.json"
        if alt.exists():
            default_config = alt

    parser.add_argument("--config", default=str(default_config))
    parser.add_argument("--output", help="spreadsheet path (.xlsx)")
    parser.add_argument("--runs", type=int,
                        help="measured runs per input")
    parser.add_argument("--note", default="", help="label for this experiment")
    parser.add_argument("--open", action="store_true",
                        help="open the spreadsheet when done")
    parser.add_argument("--no-sheet", action="store_true",
                        help="do not write the Excel file")
    parser.add_argument("--gsheet", action="store_true",
                        help="also write to Google Sheets")
    parser.add_argument("--no-gsheet", action="store_true",
                        help="do not write to Google Sheets")
    harness.add_backend_arguments(parser)

    args = parser.parse_args()

    # ----- configuration -----

    try:
        config_path = Path(args.config).resolve()
        config = harness.load_config(config_path)

        languages = config["languages"]
        programs = config["programs"]

        program_text, source_text, target_text = parse_request(args)

        program = resolve_program(program_text, programs)
        source = resolve_language(source_text, languages)
        target = resolve_language(target_text, languages)

    except Exception as e:
        print(f"Error: {e}")
        return 2

    if source is not None and source == target:
        print("Source and target language must differ.")
        return 2

    # Experiments always measure performance.
    harness.apply_performance_overrides(config, enabled=True, runs=args.runs)

    try:
        harness.apply_backend_overrides(
            config, args.backend, args.llm_model, args.llm_effort
        )
        backend = harness.transpiler_backend(config)
        backend_label = harness.describe_backend(config)
    except Exception as e:
        print(f"Error: {e}")
        return 2

    if not psutil_available():
        print(
            "NOTE: psutil is not installed - only wall-clock time will be "
            "recorded. Install it with: pip install psutil\n"
        )

    selected_programs = [program] if program else list(programs)
    sources = [source] if source else list(languages)

    # ----- preflight: stop before wasting a run (and a spreadsheet tab) -----

    involved = set(sources)
    involved |= {target} if target else set(languages)

    problems = harness.preflight(config, sorted(involved))

    if problems:
        print("Cannot start the experiment - required tools are missing:")
        for problem in problems:
            print(f"  - {problem}")
        print(
            "\nFix PATH / install the tool (check with "
            "`where.exe <name>` in this same terminal), then run again. "
            "Nothing was written to any spreadsheet."
        )
        return 2

    # ----- run -----

    started = datetime.now()
    prefix = "llm" if backend == "llm" else "exp"
    experiment_id = started.strftime(f"{prefix}-%Y%m%d-%H%M%S")

    print("=" * 70)
    print(f"EXPERIMENT {experiment_id}")
    print(
        f"  programs: {program or 'all'}   "
        f"from: {source or 'all'}   to: {target or 'all'}"
    )
    print(f"  transpiler: {backend_label}")
    print("=" * 70)

    all_results = []

    for program_name in selected_programs:
        for source_language in sources:

            if program_name and source_language not in (
                programs[program_name].get("files", {})
            ):
                continue

            try:
                all_results.extend(harness.test_program(
                    config,
                    program_name,
                    programs[program_name],
                    target_filter=target,
                    source_filter=source_language,
                ))
            except Exception as e:
                print(f"\nERROR while testing {program_name}: {e}")

    harness.print_summary(all_results)
    harness.print_perf_summary(all_results)
    harness.print_llm_usage(config)

    # ----- spreadsheet -----

    if not all_results:
        print("Nothing was run, so nothing was written to the spreadsheet.")
        return 1

    base_dir = Path(config["_base_dir"])

    meta = {
        "experiment_id": experiment_id,
        "timestamp": started,
        "note": args.note,
        "git_commit": git_commit(base_dir),
        "host": host_description(),
        "command": "experiment.py " + " ".join(sys.argv[1:]),
        "transpiler": backend_label,
    }

    if not args.no_sheet:
        try:
            from results_store import append_experiment
        except ImportError as e:
            print(f"Cannot write spreadsheet: {e}\n"
                  "Install it with: pip install openpyxl")
            args.no_sheet = True

    if not args.no_sheet:
        sheet_setting = (
            args.output
            or config.get("experiments", {}).get("spreadsheet")
            or "experiments/experiments.xlsx"
        )
        sheet_path = harness.resolve_path(base_dir, sheet_setting)

        written = append_experiment(sheet_path, meta, all_results)

        print(f"Results appended to: {written}")
        print(f"Experiment ID:       {experiment_id}")

        if args.open:
            try:
                if sys.platform.startswith("win"):
                    os.startfile(str(written))  # noqa
                elif sys.platform == "darwin":
                    subprocess.run(["open", str(written)])
                else:
                    subprocess.run(["xdg-open", str(written)])
            except Exception as e:
                print(f"Could not open the spreadsheet: {e}")

    # ----- Google Sheets -----

    gsettings = config.get("google_sheets", {})
    use_google = (
        not args.no_gsheet
        and (args.gsheet or gsettings.get("enabled", False))
    )

    if use_google:
        try:
            import gsheets_store

            spreadsheet = gsheets_store.connect(gsettings, base_dir)
            tab, url = gsheets_store.append_experiment(
                spreadsheet, meta, all_results
            )
            print(f"Google Sheets tab:   {tab}")
            print(f"                     {url}")

        except Exception as e:
            # Never lose a finished experiment because of a network or
            # permission problem: the Excel file (if enabled) already has it.
            print(f"\nWARNING: could not write to Google Sheets: {e}")

    failed = any(r.errors or r.failed > 0 for r in all_results)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())