"""
perf.py - process-level performance measurement for the grand-transpiler
test harness.

Measures, for every command that is executed:
    * wall-clock time
    * CPU time (user + system), summed over the whole process tree
    * peak memory (resident set size), summed over the whole process tree

The process tree matters: `npx tsx file.ts` launches node, `dotnet-script`
launches dotnet, and `java` may spawn helper processes.  Measuring only the
direct child would miss most of the real work.

Requires `psutil` (pip install psutil).  If it is missing, wall-clock time is
still recorded and CPU / memory are reported as None.

Accuracy notes
--------------
* Memory and CPU are *sampled* (default every 10 ms).  Very short programs
  (a few ms) may be captured with only one or two samples, so CPU time can be
  slightly under-reported and the memory peak may be missed.  Wall time is
  exact.
* Timings include interpreter / runtime start-up and (for dotnet-script and
  tsx) JIT / compile time.  See the README notes in the chat for how to
  separate "start-up" from "work".
"""

from __future__ import annotations

import statistics
import subprocess
import threading
import time
from dataclasses import dataclass, asdict
from typing import List, Optional

try:
    import psutil
except ImportError:  # pragma: no cover
    psutil = None

try:
    import resource  # POSIX only: exact CPU time of reaped child processes
except ImportError:  # Windows
    resource = None


def psutil_available() -> bool:
    return psutil is not None


# =========================================================
# DATA STRUCTURES
# =========================================================

@dataclass
class Sample:
    """Metrics for a single execution of a command."""
    wall_s: float
    cpu_user_s: Optional[float] = None
    cpu_sys_s: Optional[float] = None
    peak_rss_mb: Optional[float] = None

    @property
    def cpu_total_s(self) -> Optional[float]:
        if self.cpu_user_s is None or self.cpu_sys_s is None:
            return None
        return self.cpu_user_s + self.cpu_sys_s


@dataclass
class RunOutcome:
    """Duck-type compatible with subprocess.CompletedProcess."""
    returncode: int
    stdout: str
    stderr: str
    sample: Sample


@dataclass
class PerfSummary:
    """Aggregate of several repeated executions."""
    runs: int
    wall_median: float
    wall_mean: float
    wall_min: float
    wall_max: float
    wall_stdev: float
    cpu_median: Optional[float] = None
    cpu_util_pct: Optional[float] = None   # cpu_median / wall_median * 100
    mem_peak_mb: Optional[float] = None    # max of per-run peaks

    def to_dict(self):
        return asdict(self)


def summarize(samples: List[Sample]) -> Optional[PerfSummary]:
    if not samples:
        return None

    walls = [s.wall_s for s in samples]
    cpus = [s.cpu_total_s for s in samples if s.cpu_total_s is not None]
    mems = [s.peak_rss_mb for s in samples if s.peak_rss_mb is not None]

    wall_median = statistics.median(walls)
    cpu_median = statistics.median(cpus) if cpus else None

    return PerfSummary(
        runs=len(samples),
        wall_median=wall_median,
        wall_mean=statistics.fmean(walls),
        wall_min=min(walls),
        wall_max=max(walls),
        wall_stdev=statistics.stdev(walls) if len(walls) > 1 else 0.0,
        cpu_median=cpu_median,
        cpu_util_pct=(
            cpu_median / wall_median * 100
            if cpu_median is not None and wall_median > 0
            else None
        ),
        mem_peak_mb=max(mems) if mems else None,
    )


# =========================================================
# PROCESS-TREE SAMPLER
# =========================================================

class _TreeSampler(threading.Thread):
    """Polls a process and all of its descendants."""

    def __init__(self, root, interval):
        super().__init__(daemon=True)
        self.root = root
        self.interval = interval
        self.stop_event = threading.Event()
        self.peak_rss = 0
        # (pid, create_time) -> (user, system); keeps the last value seen
        # for every process, including ones that have since exited.
        self.cpu = {}

    def run(self):
        while True:
            self._sample()
            if self.stop_event.wait(self.interval):
                break

    def _sample(self):
        try:
            procs = [self.root] + self.root.children(recursive=True)
        except psutil.Error:
            return

        rss_total = 0

        for p in procs:
            try:
                with p.oneshot():
                    rss_total += p.memory_info().rss
                    times = p.cpu_times()
                    self.cpu[(p.pid, p.create_time())] = (
                        times.user, times.system
                    )
            except psutil.Error:
                continue

        if rss_total > self.peak_rss:
            self.peak_rss = rss_total

    def stop(self):
        self.stop_event.set()
        self.join(timeout=2)


def _kill_tree(proc):
    try:
        children = proc.children(recursive=True)
    except psutil.Error:
        children = []

    for child in children:
        try:
            child.kill()
        except psutil.Error:
            pass

    try:
        proc.kill()
    except psutil.Error:
        pass


# =========================================================
# PUBLIC API
# =========================================================

def run_measured(
    argv,
    cwd=None,
    stdin=None,
    timeout=30,
    sample_interval=0.01,
    env=None
) -> RunOutcome:
    """
    Run `argv` (no shell) and measure it.

    Raises subprocess.TimeoutExpired on timeout, like subprocess.run.
    """

    if psutil is None:
        start = time.perf_counter()
        completed = subprocess.run(
            argv,
            cwd=cwd,
            input=stdin,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=timeout,
            env=env,
        )
        wall = time.perf_counter() - start
        return RunOutcome(
            completed.returncode,
            completed.stdout,
            completed.stderr,
            Sample(wall_s=wall),
        )

    start = time.perf_counter()
    rusage_before = (
        resource.getrusage(resource.RUSAGE_CHILDREN) if resource else None
    )

    proc = psutil.Popen(
        argv,
        cwd=cwd,
        stdin=subprocess.PIPE if stdin is not None else subprocess.DEVNULL,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        encoding="utf-8",
        errors="replace",
        env=env,
    )

    sampler = _TreeSampler(proc, sample_interval)
    sampler.start()

    try:
        stdout, stderr = proc.communicate(input=stdin, timeout=timeout)
    except subprocess.TimeoutExpired:
        _kill_tree(proc)
        sampler.stop()
        proc.communicate()
        raise
    except BaseException:
        _kill_tree(proc)
        sampler.stop()
        raise

    wall = time.perf_counter() - start
    sampler.stop()

    user = sum(v[0] for v in sampler.cpu.values())
    system = sum(v[1] for v in sampler.cpu.values())

    # On Linux/macOS the kernel reports the exact CPU time of every reaped
    # descendant; prefer it when it is larger than what sampling saw
    # (sampling misses the last few milliseconds of short programs).
    # On Windows sampled values are used.
    if rusage_before is not None:
        after = resource.getrusage(resource.RUSAGE_CHILDREN)
        exact_user = after.ru_utime - rusage_before.ru_utime
        exact_sys = after.ru_stime - rusage_before.ru_stime

        if exact_user + exact_sys > user + system:
            user, system = exact_user, exact_sys

    return RunOutcome(
        proc.returncode,
        stdout,
        stderr,
        Sample(
            wall_s=wall,
            cpu_user_s=user,
            cpu_sys_s=system,
            peak_rss_mb=sampler.peak_rss / (1024 * 1024),
        ),
    )


def format_summary(perf: Optional[PerfSummary]) -> str:
    """Short human-readable string for console output."""
    if perf is None:
        return ""

    parts = [f"{perf.wall_median * 1000:.1f} ms"]

    if perf.cpu_median is not None:
        parts.append(f"cpu {perf.cpu_median * 1000:.0f} ms")

    if perf.mem_peak_mb is not None:
        parts.append(f"{perf.mem_peak_mb:.1f} MB")

    return ", ".join(parts)