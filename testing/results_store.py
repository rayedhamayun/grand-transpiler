"""
results_store.py - appends experiment results to an Excel workbook and
rebuilds a dashboard (summary tables + native Excel charts).

Workbook layout
---------------
Dashboard  Rebuilt on every save.  Summary tables built from formulas over
           the two data sheets, plus charts.  Do not hand-edit this sheet
           (changes are overwritten); put your own analysis on new sheets.
Runs       One row per (experiment, program, source->target) pair.
Cases      One row per test input; raw per-input performance numbers.

The Runs / Cases sheets are append-only, so history accumulates across
experiments.  Each row carries an Experiment ID; the Dashboard has a filter
cell (B3) to look at a single experiment or at everything.

Notes
-----
* openpyxl cannot keep charts of a workbook it loads, which is why the
  Dashboard (and its charts) is deleted and recreated on each save.  The
  data sheets contain no charts, so nothing is lost.
* Formulas have no cached values until Excel (or LibreOffice) opens the file;
  the workbook is flagged to recalculate on load.
* If the workbook is open in Excel the save fails (file lock); the results
  are then written to a sibling file named <name>.<experiment-id>.xlsx so
  nothing is lost.
"""

from datetime import datetime
from pathlib import Path

from openpyxl import Workbook, load_workbook
from openpyxl.chart import BarChart, Reference
from openpyxl.styles import Alignment, Font, PatternFill
from openpyxl.utils import get_column_letter

FONT = "Arial"

HEADER_FONT = Font(name=FONT, bold=True, color="FFFFFF", size=10)
HEADER_FILL = PatternFill("solid", start_color="1F3864")
BODY_FONT = Font(name=FONT, size=10)
TITLE_FONT = Font(name=FONT, bold=True, size=14)
NOTE_FONT = Font(name=FONT, italic=True, size=9, color="595959")
INPUT_FONT = Font(name=FONT, size=10, color="0000FF")
INPUT_FILL = PatternFill("solid", start_color="FFFF00")

# ---------------------------------------------------------
# Sheet schemas
# ---------------------------------------------------------

CASES_HEADERS = [
    "Experiment ID", "Timestamp", "Program", "Source", "Target",
    "Test", "Arguments", "Status",
    "Src runtime (s)", "Tgt runtime (s)", "Runtime ratio (tgt/src)",
    "Src CPU (s)", "Tgt CPU (s)", "CPU ratio (tgt/src)",
    "Src peak mem (MB)", "Tgt peak mem (MB)", "Memory ratio (tgt/src)",
    "Src runtime stdev (s)", "Tgt runtime stdev (s)", "Measured runs",
]

RUNS_HEADERS = [
    "Experiment ID", "Timestamp", "Note", "Program", "Source", "Target",
    "Transpile OK", "Build OK",
    "Inputs", "Passed", "Failed", "Skipped", "Success rate (%)",
    "Transpile time (s)", "Source build (s)", "Target build (s)",
    "Avg runtime ratio", "Avg CPU ratio", "Avg memory ratio",
    "Duration (s)", "Git commit", "Host", "Errors",
    "Transpiler",
]

NUMBER_FORMATS = {
    "Timestamp": "yyyy-mm-dd hh:mm:ss",
    "Src runtime (s)": "0.0000", "Tgt runtime (s)": "0.0000",
    "Src CPU (s)": "0.0000", "Tgt CPU (s)": "0.0000",
    "Src peak mem (MB)": "0.0", "Tgt peak mem (MB)": "0.0",
    "Src runtime stdev (s)": "0.0000", "Tgt runtime stdev (s)": "0.0000",
    "Runtime ratio (tgt/src)": "0.00", "CPU ratio (tgt/src)": "0.00",
    "Memory ratio (tgt/src)": "0.00",
    "Success rate (%)": "0.0",
    "Transpile time (s)": "0.000", "Source build (s)": "0.000",
    "Target build (s)": "0.000", "Duration (s)": "0.0",
    "Avg runtime ratio": "0.00", "Avg CPU ratio": "0.00",
    "Avg memory ratio": "0.00",
}

COLUMN_WIDTHS = {
    "Experiment ID": 22, "Timestamp": 19, "Note": 24, "Program": 22,
    "Arguments": 16, "Git commit": 12, "Host": 28, "Errors": 50,
    "Transpiler": 26,
}


def _letters(headers):
    return {name: get_column_letter(i + 1) for i, name in enumerate(headers)}


C = _letters(CASES_HEADERS)   # column letters on the Cases sheet
R = _letters(RUNS_HEADERS)    # column letters on the Runs sheet


def _col(sheet, letters, name):
    """Whole-column reference such as Cases!$K:$K"""
    letter = letters[name]
    return f"{sheet}!${letter}:${letter}"


# ---------------------------------------------------------
# Data sheets
# ---------------------------------------------------------

def _get_data_sheet(wb, name, headers):
    if name in wb.sheetnames:
        ws = wb[name]

        # Workbooks made before a column was added: name the new columns.
        for i, header in enumerate(headers, start=1):
            cell = ws.cell(row=1, column=i)
            if cell.value is None:
                cell.value = header
                cell.font = HEADER_FONT
                cell.fill = HEADER_FILL
                cell.alignment = Alignment(
                    horizontal="center", vertical="center", wrap_text=True
                )
                ws.column_dimensions[get_column_letter(i)].width = (
                    COLUMN_WIDTHS.get(header, 14)
                )

        ws.auto_filter.ref = f"A1:{get_column_letter(len(headers))}1"
        return ws

    ws = wb.create_sheet(name)
    ws.append(headers)

    for i, header in enumerate(headers, start=1):
        cell = ws.cell(row=1, column=i)
        cell.font = HEADER_FONT
        cell.fill = HEADER_FILL
        cell.alignment = Alignment(
            horizontal="center", vertical="center", wrap_text=True
        )
        ws.column_dimensions[get_column_letter(i)].width = (
            COLUMN_WIDTHS.get(header, 14)
        )

    ws.row_dimensions[1].height = 32
    ws.freeze_panes = "A2"
    ws.auto_filter.ref = f"A1:{get_column_letter(len(headers))}1"

    return ws


def _append_row(ws, headers, values):
    """Append a row and apply fonts / number formats."""
    ws.append(values)
    row = ws.max_row

    for i, header in enumerate(headers, start=1):
        cell = ws.cell(row=row, column=i)
        cell.font = BODY_FONT

        if header in NUMBER_FORMATS:
            cell.number_format = NUMBER_FORMATS[header]

    return row


def _perf(perf, field):
    return getattr(perf, field) if perf is not None else None


def _avgifs(value_header, criteria):
    """
    AVERAGEIFS over the Cases sheet.
    criteria: list of (cases_header, expression)
    """
    parts = ",".join(
        f"{_col('Cases', C, header)},{expr}" for header, expr in criteria
    )

    return (
        f"AVERAGEIFS({_col('Cases', C, value_header)},{parts})"
    )


def _case_rows(meta, result):
    for case in result.cases:
        s, t = case.source_perf, case.target_perf

        yield [
            meta["experiment_id"],
            meta["timestamp"],
            result.program,
            result.source_language,
            result.target_language,
            case.test_name,
            " ".join(case.arguments),
            case.status,
            _perf(s, "wall_median"),
            _perf(t, "wall_median"),
            None,                       # runtime ratio  (formula)
            _perf(s, "cpu_median"),
            _perf(t, "cpu_median"),
            None,                       # CPU ratio      (formula)
            _perf(s, "mem_peak_mb"),
            _perf(t, "mem_peak_mb"),
            None,                       # memory ratio   (formula)
            _perf(s, "wall_stdev"),
            _perf(t, "wall_stdev"),
            _perf(t, "runs"),
        ]


def _ratio_formula(row, src_header, tgt_header):
    s = f"{C[src_header]}{row}"
    t = f"{C[tgt_header]}{row}"
    return f'=IF(AND(ISNUMBER({s}),ISNUMBER({t})),IF({s}>0,{t}/{s},""),"")'


def _write_cases(wb, meta, results):
    ws = _get_data_sheet(wb, "Cases", CASES_HEADERS)

    for result in results:
        for values in _case_rows(meta, result):
            row = ws.max_row + 1

            values[CASES_HEADERS.index("Runtime ratio (tgt/src)")] = (
                _ratio_formula(row, "Src runtime (s)", "Tgt runtime (s)")
            )
            values[CASES_HEADERS.index("CPU ratio (tgt/src)")] = (
                _ratio_formula(row, "Src CPU (s)", "Tgt CPU (s)")
            )
            values[CASES_HEADERS.index("Memory ratio (tgt/src)")] = (
                _ratio_formula(row, "Src peak mem (MB)", "Tgt peak mem (MB)")
            )

            _append_row(ws, CASES_HEADERS, values)


def _write_runs(wb, meta, results):
    ws = _get_data_sheet(wb, "Runs", RUNS_HEADERS)

    for result in results:
        row = ws.max_row + 1

        def avg_ratio(ratio_header):
            return "=IFERROR(" + _avgifs(ratio_header, [
                ("Experiment ID", f"{R['Experiment ID']}{row}"),
                ("Program", f"{R['Program']}{row}"),
                ("Source", f"{R['Source']}{row}"),
                ("Target", f"{R['Target']}{row}"),
                ("Status", '"PASS"'),
            ]) + ',"")'

        inputs = f"{R['Inputs']}{row}"
        passed = f"{R['Passed']}{row}"
        skipped = f"{R['Skipped']}{row}"

        values = [
            meta["experiment_id"],
            meta["timestamp"],
            meta.get("note", ""),
            result.program,
            result.source_language,
            result.target_language,
            "yes" if result.transpile_ok else "no",
            "yes" if result.build_ok else "no",
            result.planned,
            result.passed,
            result.failed,
            result.skipped,
            f"=IF({inputs}-{skipped}>0,{passed}/({inputs}-{skipped})*100,0)",
            result.transpile_s,
            result.source_build_s,
            result.target_build_s,
            avg_ratio("Runtime ratio (tgt/src)"),
            avg_ratio("CPU ratio (tgt/src)"),
            avg_ratio("Memory ratio (tgt/src)"),
            result.duration,
            meta.get("git_commit", ""),
            meta.get("host", ""),
            "; ".join(result.errors)[:1000],
            meta.get("transpiler", "grandc"),
        ]

        _append_row(ws, RUNS_HEADERS, values)


# ---------------------------------------------------------
# Dashboard
# ---------------------------------------------------------

def _distinct(wb):
    """Programs and (source, target) pairs present in the Runs sheet."""
    programs, pairs = [], []
    combos = []

    ws = wb["Runs"]
    p_i = RUNS_HEADERS.index("Program")
    s_i = RUNS_HEADERS.index("Source")
    t_i = RUNS_HEADERS.index("Target")

    for row in ws.iter_rows(min_row=2, values_only=True):
        program, source, target = row[p_i], row[s_i], row[t_i]

        if program is None:
            continue

        if program not in programs:
            programs.append(program)
        if (source, target) not in pairs:
            pairs.append((source, target))
        if (program, source, target) not in combos:
            combos.append((program, source, target))

    pairs.sort()
    order = {p: i for i, p in enumerate(programs)}
    combos.sort(key=lambda c: (c[1], c[2], order[c[0]]))

    return pairs, combos


def _style_header(ws, row, first_col, last_col):
    for col in range(first_col, last_col + 1):
        cell = ws.cell(row=row, column=col)
        cell.font = HEADER_FONT
        cell.fill = HEADER_FILL
        cell.alignment = Alignment(
            horizontal="center", vertical="center", wrap_text=True
        )

    ws.row_dimensions[row].height = 32


def _bar_chart(ws, title, y_title, cat_col, first_data_col, last_data_col,
               header_row, last_row, anchor, show_legend):
    chart = BarChart()
    chart.type = "col"
    chart.title = title
    chart.y_axis.title = y_title
    chart.roundedCorners = False
    chart.x_axis.delete = False
    chart.y_axis.delete = False
    chart.height = 8.5
    chart.width = 20

    data = Reference(
        ws, min_col=first_data_col, max_col=last_data_col,
        min_row=header_row, max_row=last_row
    )
    cats = Reference(
        ws, min_col=cat_col, min_row=header_row + 1, max_row=last_row
    )
    chart.add_data(data, titles_from_data=True)
    chart.set_categories(cats)

    chart.title.overlay = False
    chart.y_axis.title.overlay = False

    if show_legend:
        chart.legend.position = "b"
        chart.legend.overlay = False
    else:
        chart.legend = None

    ws.add_chart(chart, anchor)


def _build_dashboard(wb):
    if "Dashboard" in wb.sheetnames:
        del wb["Dashboard"]

    ws = wb.create_sheet("Dashboard", 0)
    ws.sheet_view.showGridLines = False

    ws["A1"] = "Grand Transpiler - experiment dashboard"
    ws["A1"].font = TITLE_FONT

    ws["A2"] = (
        "Ratios are target / source: 1.00 = same as the original, "
        "2.00 = transpiled code is twice as slow / uses twice the "
        "memory. Performance figures use passing test cases only. "
        "Includes runtime start-up / JIT time."
    )
    ws["A2"].font = NOTE_FONT

    ws["A3"] = "Experiment filter (blank = all):"
    ws["A3"].font = Font(name=FONT, bold=True, size=10)
    ws["B3"].fill = INPUT_FILL
    ws["B3"].font = INPUT_FONT
    ws["C3"] = (
        "Paste an Experiment ID from the Runs sheet to isolate one run, or "
        "use exp-* for grandc runs and llm-* for LLM runs."
    )
    ws["C3"].font = NOTE_FONT

    ws["A4"] = "Effective criteria:"
    ws["A4"].font = NOTE_FONT
    ws["B4"] = '=IF(B3="","*",B3)'
    ws["B4"].font = NOTE_FONT

    crit = "$B$4"

    pairs, combos = _distinct(wb)

    ws.column_dimensions["A"].width = 38
    for letter in "BCDEFGHIJ":
        ws.column_dimensions[letter].width = 15

    if not pairs:
        ws["A6"] = "No data yet - run an experiment."
        ws["A6"].font = BODY_FONT
        return

    exp_c = _col("Runs", R, "Experiment ID")

    # ---------------- Table 1: per language pair ----------------

    ws["A6"] = "By language pair (all programs)"
    ws["A6"].font = Font(name=FONT, bold=True, size=11)

    t1_header = 7
    headers = ["Pair", "Source", "Target", "Success rate (%)",
               "Avg runtime ratio", "Avg CPU ratio", "Avg memory ratio"]

    for i, h in enumerate(headers, start=1):
        ws.cell(row=t1_header, column=i, value=h)
    _style_header(ws, t1_header, 1, len(headers))

    for offset, (source, target) in enumerate(pairs, start=1):
        r = t1_header + offset

        ws.cell(row=r, column=1, value=f'=B{r}&" -> "&C{r}')
        ws.cell(row=r, column=2, value=source)
        ws.cell(row=r, column=3, value=target)

        def sumifs(header):
            return (
                f"SUMIFS({_col('Runs', R, header)},"
                f"{_col('Runs', R, 'Source')},$B{r},"
                f"{_col('Runs', R, 'Target')},$C{r},"
                f"{exp_c},{crit})"
            )

        ws.cell(
            row=r, column=4,
            value=(
                f"=IFERROR({sumifs('Passed')}/"
                f"({sumifs('Inputs')}-{sumifs('Skipped')})*100,0)"
            )
        ).number_format = "0.0"

        for col, ratio in ((5, "Runtime ratio (tgt/src)"),
                           (6, "CPU ratio (tgt/src)"),
                           (7, "Memory ratio (tgt/src)")):
            ws.cell(
                row=r, column=col,
                value="=IFERROR(" + _avgifs(ratio, [
                    ("Source", f"$B{r}"),
                    ("Target", f"$C{r}"),
                    ("Experiment ID", crit),
                    ("Status", '"PASS"'),
                ]) + ',"")'
            ).number_format = "0.00"

        for col in range(1, 8):
            ws.cell(row=r, column=col).font = BODY_FONT

    t1_last = t1_header + len(pairs)

    # ---------------- Table 2: per program and pair ----------------

    t2_title = t1_last + 2
    ws.cell(row=t2_title, column=1, value="By program and language pair")
    ws.cell(row=t2_title, column=1).font = Font(
        name=FONT, bold=True, size=11
    )

    t2_header = t2_title + 1
    headers2 = ["Program / pair", "Program", "Source", "Target",
                "Avg src runtime (s)", "Avg tgt runtime (s)",
                "Runtime ratio", "Avg src mem (MB)", "Avg tgt mem (MB)",
                "Success rate (%)"]

    for i, h in enumerate(headers2, start=1):
        ws.cell(row=t2_header, column=i, value=h)
    _style_header(ws, t2_header, 1, len(headers2))

    for offset, (program, source, target) in enumerate(combos, start=1):
        r = t2_header + offset

        ws.cell(row=r, column=1, value=f'=B{r}&": "&C{r}&" -> "&D{r}')
        ws.cell(row=r, column=2, value=program)
        ws.cell(row=r, column=3, value=source)
        ws.cell(row=r, column=4, value=target)

        crit_list = [
            ("Program", f"$B{r}"),
            ("Source", f"$C{r}"),
            ("Target", f"$D{r}"),
            ("Experiment ID", crit),
            ("Status", '"PASS"'),
        ]

        for col, header, fmt in (
            (5, "Src runtime (s)", "0.0000"),
            (6, "Tgt runtime (s)", "0.0000"),
            (8, "Src peak mem (MB)", "0.0"),
            (9, "Tgt peak mem (MB)", "0.0"),
        ):
            ws.cell(
                row=r, column=col,
                value="=IFERROR(" + _avgifs(header, crit_list) + ',"")'
            ).number_format = fmt

        ws.cell(
            row=r, column=7,
            value=f'=IF(AND(ISNUMBER(E{r}),ISNUMBER(F{r})),'
                  f'IF(E{r}>0,F{r}/E{r},""),"")'
        ).number_format = "0.00"

        def sumifs2(header):
            return (
                f"SUMIFS({_col('Runs', R, header)},"
                f"{_col('Runs', R, 'Program')},$B{r},"
                f"{_col('Runs', R, 'Source')},$C{r},"
                f"{_col('Runs', R, 'Target')},$D{r},"
                f"{exp_c},{crit})"
            )

        ws.cell(
            row=r, column=10,
            value=(
                f"=IFERROR({sumifs2('Passed')}/"
                f"({sumifs2('Inputs')}-{sumifs2('Skipped')})*100,0)"
            )
        ).number_format = "0.0"

        for col in range(1, 11):
            ws.cell(row=r, column=col).font = BODY_FONT

    t2_last = t2_header + len(combos)

    # ---------------- Charts (to the right of the tables) ----------------

    ws.column_dimensions["K"].width = 3

    _bar_chart(
        ws, "Runtime ratio by language pair (1.0 = same speed)",
        "target / source", 1, 5, 5, t1_header, t1_last, "L2", False
    )
    _bar_chart(
        ws, "CPU and memory ratio by language pair",
        "target / source", 1, 6, 7, t1_header, t1_last, "L20", True
    )
    _bar_chart(
        ws, "Success rate by language pair",
        "% of inputs passed", 1, 4, 4, t1_header, t1_last, "L38", False
    )
    _bar_chart(
        ws, "Runtime: source vs transpiled program",
        "median seconds", 1, 5, 6, t2_header, t2_last, "L56", True
    )
    _bar_chart(
        ws, "Peak memory: source vs transpiled program",
        "MB", 1, 8, 9, t2_header, t2_last, "L74", True
    )


# ---------------------------------------------------------
# Public API
# ---------------------------------------------------------

def append_experiment(xlsx_path, meta, results):
    """
    Append the results of one experiment to the workbook and rebuild the
    dashboard.

    meta: dict with experiment_id, timestamp (datetime), note, git_commit,
          host.
    Returns the path that was actually written.
    """

    xlsx_path = Path(xlsx_path)
    xlsx_path.parent.mkdir(parents=True, exist_ok=True)

    if xlsx_path.exists():
        wb = load_workbook(xlsx_path)
    else:
        wb = Workbook()
        wb.remove(wb.active)

    _write_cases(wb, meta, results)
    _write_runs(wb, meta, results)
    _build_dashboard(wb)

    wb.calculation.fullCalcOnLoad = True

    try:
        wb.save(xlsx_path)
        return xlsx_path

    except PermissionError:
        fallback = xlsx_path.with_name(
            f"{xlsx_path.stem}.{meta['experiment_id']}{xlsx_path.suffix}"
        )
        wb.save(fallback)
        print(
            f"\nWARNING: '{xlsx_path}' is locked (open in Excel?). "
            f"Results were saved to '{fallback}' instead."
        )
        return fallback