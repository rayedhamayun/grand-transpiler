"""
gsheets_store.py - write each experiment to its own tab ("Experiment 1",
"Experiment 2", ...) of an EXISTING Google spreadsheet.

Authentication uses a Google *service account* (a robot account with its own
e-mail address).  You share the spreadsheet with that e-mail address once;
the script then needs no browser login.  Setup steps: README.md, section
"Runtime suite (testing/)", "Google Sheets".

Each "Experiment N" tab contains
    * metadata (experiment id, date, note, git commit, host, command)
    * a table per program and language pair (pass rate, runtimes, memory,
      ratios)
    * a table per test input
    * two charts (runtime and memory, source vs transpiled)
A tab called "Experiments Log" gets one summary row per experiment so runs
can be compared at a glance.

Requires:  pip install gspread
"""

import os
import re
import statistics
from pathlib import Path

LOG_SHEET = "Experiments Log"
TAB_PATTERN = re.compile(r"^Experiment (\d+)$")

SUMMARY_HEADERS = [
    "Program / pair", "Program", "Source", "Target",
    "Inputs", "Passed", "Failed", "Skipped", "Success rate (%)",
    "Src runtime (s)", "Tgt runtime (s)", "Runtime ratio (tgt/src)",
    "Src peak mem (MB)", "Tgt peak mem (MB)", "Memory ratio (tgt/src)",
    "CPU ratio (tgt/src)", "Transpile time (s)", "Errors",
]

CASE_HEADERS = [
    "Program", "Source", "Target", "Test", "Arguments", "Status",
    "Src runtime (s)", "Tgt runtime (s)", "Runtime ratio (tgt/src)",
    "Src CPU (s)", "Tgt CPU (s)", "Src peak mem (MB)", "Tgt peak mem (MB)",
]

LOG_HEADERS = [
    "Tab", "Experiment ID", "Date", "Note", "Git commit", "Command",
    "Inputs", "Passed", "Success rate (%)",
    "Avg runtime ratio", "Avg memory ratio", "Transpiler",
]

HEADER_FORMAT = {
    "backgroundColor": {"red": 0.12, "green": 0.22, "blue": 0.39},
    "textFormat": {
        "bold": True,
        "foregroundColor": {"red": 1, "green": 1, "blue": 1},
    },
    "horizontalAlignment": "CENTER",
    "wrapStrategy": "WRAP",
}


# =========================================================
# CONNECTION
# =========================================================

def connect(settings, base_dir):
    """
    settings: the "google_sheets" section of config.json
        {
          "spreadsheet": "<spreadsheet id or full URL>",
          "credentials_file": "service_account.json"
        }
    """
    try:
        import gspread
    except ImportError as e:
        raise RuntimeError(
            "gspread is not installed. Run: pip install gspread"
        ) from e

    credentials = (
        settings.get("credentials_file")
        or os.environ.get("GOOGLE_APPLICATION_CREDENTIALS")
    )

    if not credentials:
        raise RuntimeError(
            "No credentials file. Set google_sheets.credentials_file in "
            "config.json (or the GOOGLE_APPLICATION_CREDENTIALS variable)."
        )

    credentials_path = Path(credentials)
    if not credentials_path.is_absolute():
        credentials_path = Path(base_dir) / credentials_path

    if not credentials_path.is_file():
        raise RuntimeError(
            f"Credentials file not found: {credentials_path}"
        )

    target = settings.get("spreadsheet")
    if not target:
        raise RuntimeError(
            "Set google_sheets.spreadsheet (spreadsheet id or URL)."
        )

    client = gspread.service_account(filename=str(credentials_path))

    if str(target).startswith("http"):
        return client.open_by_url(target)

    return client.open_by_key(target)


# =========================================================
# HELPERS
# =========================================================

def _safe(value):
    """Round numbers, blank out None, neutralise formula injection."""
    if value is None:
        return ""

    if isinstance(value, float):
        return round(value, 6)

    if isinstance(value, str) and value[:1] in ("=", "+", "-", "@"):
        return "'" + value

    return value


def _ratio(numerator, denominator):
    if numerator in (None, "") or denominator in (None, ""):
        return ""
    if denominator <= 0:
        return ""
    return round(numerator / denominator, 6)


def _next_number(spreadsheet):
    numbers = [
        int(m.group(1))
        for w in spreadsheet.worksheets()
        if (m := TAB_PATTERN.match(w.title))
    ]
    return max(numbers, default=0) + 1


def _col_letter(index):
    """0-based column index -> A, B, ... Z, AA ..."""
    letters = ""
    index += 1
    while index:
        index, rem = divmod(index - 1, 26)
        letters = chr(65 + rem) + letters
    return letters


# =========================================================
# TAB CONTENT
# =========================================================

def _summary_row(result):
    def src(getter):
        return result.avg_metric("source", getter)

    def tgt(getter):
        return result.avg_metric("target", getter)

    src_rt = src(lambda p: p.wall_median)
    tgt_rt = tgt(lambda p: p.wall_median)
    src_mem = src(lambda p: p.mem_peak_mb)
    tgt_mem = tgt(lambda p: p.mem_peak_mb)

    rate = (
        result.passed / (result.planned - result.skipped) * 100
        if result.planned - result.skipped > 0 else 0
    )

    return [
        f"{result.program}: {result.source_language} -> "
        f"{result.target_language}",
        result.program, result.source_language, result.target_language,
        result.planned, result.passed, result.failed, result.skipped,
        round(rate, 1),
        _safe(src_rt), _safe(tgt_rt), _safe(result.avg_runtime_ratio),
        _safe(src_mem), _safe(tgt_mem), _safe(result.avg_memory_ratio),
        _safe(result.avg_cpu_ratio), _safe(result.transpile_s),
        _safe("; ".join(result.errors)[:500]),
    ]


def _case_rows(result):
    for case in result.cases:
        s, t = case.source_perf, case.target_perf

        s_rt = s.wall_median if s else None
        t_rt = t.wall_median if t else None

        yield [
            result.program, result.source_language, result.target_language,
            case.test_name, " ".join(case.arguments), case.status,
            _safe(s_rt), _safe(t_rt),
            _ratio(t_rt, s_rt),
            _safe(s.cpu_median if s else None),
            _safe(t.cpu_median if t else None),
            _safe(s.mem_peak_mb if s else None),
            _safe(t.mem_peak_mb if t else None),
        ]


def _chart_request(sheet_id, title, y_title, header_row, last_row,
                   series_columns, anchor_row, anchor_col):
    """
    Clustered column chart.  Row/column indexes are 0-based.
    Categories come from column A ("program: src -> tgt").
    """

    def source(col):
        return {
            "sourceRange": {"sources": [{
                "sheetId": sheet_id,
                "startRowIndex": header_row,
                "endRowIndex": last_row + 1,
                "startColumnIndex": col,
                "endColumnIndex": col + 1,
            }]}
        }

    return {"addChart": {"chart": {
        "spec": {
            "title": title,
            "basicChart": {
                "chartType": "COLUMN",
                "legendPosition": "BOTTOM_LEGEND",
                "headerCount": 1,
                "axis": [
                    {"position": "BOTTOM_AXIS"},
                    {"position": "LEFT_AXIS", "title": y_title},
                ],
                "domains": [{"domain": source(0)}],
                "series": [
                    {"series": source(col), "targetAxis": "LEFT_AXIS"}
                    for col in series_columns
                ],
            },
        },
        "position": {"overlayPosition": {
            "anchorCell": {
                "sheetId": sheet_id,
                "rowIndex": anchor_row,
                "columnIndex": anchor_col,
            },
            "widthPixels": 640,
            "heightPixels": 320,
        }},
    }}}


# =========================================================
# PUBLIC API
# =========================================================

def append_experiment(spreadsheet, meta, results):
    """
    Create the next "Experiment N" tab and fill it.

    Returns (tab_title, url).
    """

    number = _next_number(spreadsheet)

    # Fill the grid ------------------------------------------------

    grid = [
        [f"Experiment {number}"],
        ["Experiment ID", meta["experiment_id"]],
        ["Date", meta["timestamp"].strftime("%Y-%m-%d %H:%M:%S")],
        ["Note", _safe(meta.get("note", ""))],
        ["Git commit", _safe(meta.get("git_commit", ""))],
        ["Host", _safe(meta.get("host", ""))],
        ["Command", _safe(meta.get("command", ""))],
        ["Transpiler", _safe(meta.get("transpiler", "grandc"))],
        [],
        ["By program and language pair  (ratios = target / source; "
         "passing tests only)"],
    ]

    summary_header_row = len(grid)          # 0-based index of header row
    grid.append(SUMMARY_HEADERS)

    for result in results:
        grid.append(_summary_row(result))

    summary_last_row = len(grid) - 1

    grid.append([])
    grid.append(["Per test input"])
    cases_header_row = len(grid)
    grid.append(CASE_HEADERS)

    for result in results:
        for row in _case_rows(result):
            grid.append(row)

    # Create the tab, retrying if someone created the same name ------

    worksheet = None
    for _ in range(5):
        title = f"Experiment {number}"
        try:
            worksheet = spreadsheet.add_worksheet(
                title=title,
                rows=max(len(grid) + 20, 100),
                cols=max(len(SUMMARY_HEADERS), len(CASE_HEADERS)) + 12,
            )
            break
        except Exception as e:
            if "already exists" not in str(e):
                raise
            number += 1

    if worksheet is None:
        raise RuntimeError("Could not create a new experiment tab.")

    grid[0] = [title]

    worksheet.update(
        range_name="A1", values=grid, value_input_option="USER_ENTERED"
    )

    # Formatting ----------------------------------------------------

    worksheet.format("A1", {"textFormat": {"bold": True, "fontSize": 14}})
    worksheet.format("A2:A7", {"textFormat": {"bold": True}})
    worksheet.format("A9", {"textFormat": {"bold": True}})

    worksheet.format(
        f"A{summary_header_row + 1}:"
        f"{_col_letter(len(SUMMARY_HEADERS) - 1)}{summary_header_row + 1}",
        HEADER_FORMAT,
    )
    worksheet.format(
        f"A{cases_header_row}", {"textFormat": {"bold": True}}
    )
    worksheet.format(
        f"A{cases_header_row + 1}:"
        f"{_col_letter(len(CASE_HEADERS) - 1)}{cases_header_row + 1}",
        HEADER_FORMAT,
    )

    try:
        worksheet.columns_auto_resize(0, len(SUMMARY_HEADERS) - 1)
    except Exception:
        pass  # cosmetic only

    # Charts --------------------------------------------------------

    requests = []

    if results:
        chart_col = len(SUMMARY_HEADERS) + 1
        requests.append(_chart_request(
            worksheet.id, "Runtime: source vs transpiled", "median seconds",
            summary_header_row, summary_last_row,
            series_columns=[9, 10],
            anchor_row=0, anchor_col=chart_col,
        ))
        requests.append(_chart_request(
            worksheet.id, "Peak memory: source vs transpiled", "MB",
            summary_header_row, summary_last_row,
            series_columns=[12, 13],
            anchor_row=17, anchor_col=chart_col,
        ))

    if requests:
        spreadsheet.batch_update({"requests": requests})

    # Log tab -------------------------------------------------------

    _append_log(spreadsheet, title, meta, results)

    url = f"{spreadsheet.url}#gid={worksheet.id}"

    return title, url


def _append_log(spreadsheet, title, meta, results):
    try:
        log = spreadsheet.worksheet(LOG_SHEET)
    except Exception:
        log = spreadsheet.add_worksheet(LOG_SHEET, rows=200, cols=12)
        log.update(
            range_name="A1", values=[LOG_HEADERS],
            value_input_option="USER_ENTERED"
        )
        log.format("A1:L1", HEADER_FORMAT)
    else:
        # Logs made before the Transpiler column existed.
        if log.acell("L1").value != LOG_HEADERS[-1]:
            log.update(range_name="L1", values=[[LOG_HEADERS[-1]]])
            log.format("L1", HEADER_FORMAT)

    planned = sum(r.planned - r.skipped for r in results)
    passed = sum(r.passed for r in results)

    runtime = [r.avg_runtime_ratio for r in results
               if r.avg_runtime_ratio is not None]
    memory = [r.avg_memory_ratio for r in results
              if r.avg_memory_ratio is not None]

    log.append_row(
        [
            title,
            meta["experiment_id"],
            meta["timestamp"].strftime("%Y-%m-%d %H:%M:%S"),
            _safe(meta.get("note", "")),
            _safe(meta.get("git_commit", "")),
            _safe(meta.get("command", "")),
            planned,
            passed,
            round(passed / planned * 100, 1) if planned else 0,
            _safe(statistics.fmean(runtime)) if runtime else "",
            _safe(statistics.fmean(memory)) if memory else "",
            _safe(meta.get("transpiler", "grandc")),
        ],
        value_input_option="USER_ENTERED",
    )