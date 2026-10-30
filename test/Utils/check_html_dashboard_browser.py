import argparse
import json
import re
import subprocess
import tempfile
from decimal import Decimal
from html import unescape
from pathlib import Path

from check_html_dashboard_data import parse_dashboard


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--browser", required=True)
    parser.add_argument("directory")
    parser.add_argument("work_directory")
    args = parser.parse_args()
    directory = Path(args.directory).resolve()
    work = Path(args.work_directory).resolve()
    pages = parse_dashboard(directory)
    expected = {}
    for filename, page in pages.items():
        expected[filename] = [
            {"headers": table["headers"], "rows": table["rows"]}
            for table in page.tables
        ]
    output = pages["output-sections.html"].tables[0]
    numeric_columns = {}
    for column, header in enumerate(output["headers"]):
        if header.startswith("Size (") or header in ("VMA", "LMA"):
            def numeric_key(row_index):
                tooltip = output["tooltips"][row_index][column]
                value = (
                    tooltip.removesuffix(" Bytes")
                    if tooltip.endswith(" Bytes")
                    else output["rows"][row_index][column]
                )
                value = value.replace(",", "").strip()
                return int(value, 16) if value.lower().startswith("0x") else Decimal(value)
            order = sorted(range(len(output["rows"])), key=numeric_key)
            numeric_columns[str(column)] = [output["rows"][row_index] for row_index in order]
    data = {
        "base": directory.as_uri() + "/",
        "pages": expected,
        "sorts": numeric_columns,
    }
    serialized = json.dumps(data).replace("<", "\\u003c")
    script = Path(__file__).with_suffix(".js").resolve().as_uri()
    harness = work / "browser-check.html"
    harness.write_text(
        '<!doctype html><html><head><meta charset="utf-8"></head><body>'
        '<pre id="result">PENDING</pre><iframe id="page" width="1200" height="900"></iframe>'
        f'<script>window.dashboardTests={serialized};</script>'
        f'<script src="{script}"></script></body></html>',
        encoding="utf-8",
    )
    with tempfile.TemporaryDirectory(prefix="dmfx-dashboard-browser-") as profile:
        result = subprocess.run(
            [args.browser, "--headless", "--no-sandbox", "--disable-gpu",
             "--disable-dev-shm-usage", "--allow-file-access-from-files",
             "--disable-background-networking", "--disable-component-update",
             "--no-first-run", f"--user-data-dir={profile}",
             "--dump-dom", "--virtual-time-budget=10000", harness.as_uri()],
            text=True, capture_output=True, timeout=45, check=False,
        )
    (work / "browser-dom.html").write_text(result.stdout, encoding="utf-8")
    (work / "browser-stderr.txt").write_text(result.stderr, encoding="utf-8")
    assert result.returncode == 0, result.stderr
    status = re.search(r'<pre id="result">(.*?)</pre>', result.stdout, re.DOTALL)
    message = unescape(status.group(1)) if status else "Browser produced no test status"
    assert message.startswith("PASS:"), message
    print(
        "Browser checks passed: all pages, filtering, reset, exact numeric "
        "sorting, rule drilldowns and responsive navigation"
    )


if __name__ == "__main__":
    main()
