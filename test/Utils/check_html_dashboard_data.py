import argparse
import json
import math
from collections import Counter
from html.parser import HTMLParser
from pathlib import Path

from check_html_dashboard import PAGES
from check_dmfx_complete import make_map_file, make_rule, make_symbol


class DashboardDataParser(HTMLParser):
    void_tags = {"meta", "link", "input", "br", "img", "hr"}

    def __init__(self):
        super().__init__()
        self.stack = []
        self.tables = []
        self.tree = []
        self.nodes = []
        self.details = []
        self.scripts = []
        self.links = []
        self.assets = []
        self.tags = []
        self.text = []
        self.table = None
        self.row = None
        self.cell = None
        self.heading = None
        self.heading_text = ""
        self.current_title = ""
        self.row_count = None
        self.row_count_text = None
        self.tip = ""
        self.in_header = False
        self.summary = None
        self.pre = None
        self.tree_depth = None
        self.anchor = None
        self.document_title = ""
        self.page_heading = ""

    def handle_starttag(self, tag, attrs):
        attributes = dict(attrs)
        self.tags.append(tag)
        if tag not in self.void_tags:
            self.stack.append(tag)
        if tag == "h2":
            self.heading = tag
            self.heading_text = ""
            self.row_count = None
        if tag == "p" and attributes.get("class") == "row-count":
            self.row_count_text = ""
        if tag == "table":
            assert self.table is None, "Nested tables are invalid"
            self.table = {
                "title": self.current_title,
                "headers": [],
                "rows": [],
                "tooltips": [],
                "row_count": self.row_count,
            }
        elif tag == "thead":
            self.in_header = True
        elif tag == "tr":
            self.row = []
            self.tips = []
        elif tag in ("td", "th"):
            self.cell = ""
            self.tip = attributes.get("title", "")
        elif tag == "details":
            self.details.append({"summary": "", "contents": None})
        elif tag == "summary":
            self.summary = ""
        elif tag == "pre":
            self.pre = ""
        elif tag == "script":
            self.scripts.append(attributes)
            self.assets.append(attributes.get("src", ""))
        elif tag == "link":
            self.assets.append(attributes.get("href", ""))
        elif tag == "a":
            self.anchor = {**attributes, "text": ""}
        if tag == "ul" and attributes.get("class") == "input-tree":
            self.tree_depth = len(self.stack)
        if tag == "li" and self.tree_depth is not None:
            node = {"text": "", "children": []}
            if self.nodes:
                self.nodes[-1]["children"].append(node)
            else:
                self.tree.append(node)
            self.nodes.append(node)

    def handle_endtag(self, tag):
        assert self.stack and self.stack[-1] == tag, (tag, self.stack)
        if tag == "h2":
            self.current_title = self.heading_text
            self.heading = None
        elif tag == "p" and self.row_count_text is not None:
            self.row_count = self.row_count_text
            self.row_count_text = None
        elif tag in ("th", "td"):
            self.row.append(self.cell)
            self.tips.append(self.tip)
            self.cell = None
        elif tag == "tr":
            if self.in_header:
                self.table["headers"] = self.row
            else:
                self.table["rows"].append(self.row)
                self.table["tooltips"].append(self.tips)
            self.row = None
        elif tag == "thead":
            self.in_header = False
        elif tag == "table":
            self.tables.append(self.table)
            self.table = None
        elif tag == "summary":
            self.details[-1]["summary"] = self.summary
            self.summary = None
        elif tag == "pre":
            self.details[-1]["contents"] = self.pre
            self.pre = None
        elif tag == "a":
            self.links.append(self.anchor)
            self.anchor = None
        if tag == "li" and self.tree_depth is not None:
            self.nodes.pop()
        if tag == "ul" and len(self.stack) == self.tree_depth:
            self.tree_depth = None
        self.stack.pop()

    def handle_data(self, text):
        self.text.append(text)
        if self.cell is not None:
            self.cell += text
        if self.heading is not None:
            self.heading_text += text
        if self.row_count_text is not None:
            self.row_count_text += text
        if self.summary is not None:
            self.summary += text
        if self.pre is not None:
            self.pre += text
        if self.anchor is not None:
            self.anchor["text"] += text
        if self.nodes and self.stack[-1] == "li":
            self.nodes[-1]["text"] += text
        if self.stack and self.stack[-1] == "title":
            self.document_title += text
        if self.stack and self.stack[-1] == "h1":
            self.page_heading += text


def parse_dashboard(directory):
    directory = Path(directory)
    pages = {}
    input_name = directory.name.removeprefix("dmfx_").removesuffix("_dashboard")
    for filename, title in PAGES.items():
        parser = DashboardDataParser()
        with (directory / filename).open(encoding="utf-8", newline="") as source:
            parser.feed(source.read())
        assert not parser.stack, (filename, parser.stack)
        assert parser.document_title == f"{title} — {input_name}", filename
        assert parser.page_heading == title, filename
        assert [(link["href"], link["text"]) for link in parser.links] == list(PAGES.items()), filename
        assert [link["href"] for link in parser.links if link.get("aria-current") == "page"] == [filename]
        assert parser.scripts == [{"src": "dashboard.js", "defer": None}], filename
        assert parser.assets == ["dashboard.css", "dashboard.js"], filename
        for asset in parser.assets:
            assert (directory / asset).is_file(), (filename, asset)
        assert "img" not in parser.tags, "An escaped payload became HTML"
        for table in parser.tables:
            assert all(len(row) == len(table["headers"]) for row in table["rows"]), filename
            if table["row_count"] is not None:
                assert table["row_count"] == f'{len(table["rows"])} rows', filename
        pages[filename] = parser
    return pages


def canonical_table(table):
    return {key: table[key] for key in ("title", "headers", "rows", "tooltips")}


def check_data(directory, reference_path):
    pages = parse_dashboard(directory)
    reference = json.loads(Path(reference_path).read_text(encoding="utf-8"))
    cell_count = 0
    for filename, expected in reference["pages"].items():
        actual_tables = pages[filename].tables
        if filename == "index.html":
            actual_tables = actual_tables[1:]
        actual = [canonical_table(table) for table in actual_tables]
        if filename == "input-analysis.html":
            actual = Counter(json.dumps(table, sort_keys=True) for table in actual)
            expected_tables = Counter(json.dumps(table, sort_keys=True) for table in expected["tables"])
        else:
            expected_tables = expected["tables"]
        assert actual == expected_tables, f"{filename}: GUI table mismatch\n{actual}\n{expected_tables}"
        cell_count += sum(len(row) for table in actual_tables for row in table["rows"])
        if "tree" in expected:
            assert pages[filename].tree == expected["tree"], "Input tree hierarchy mismatch"
        if "details" in expected:
            actual_details = [detail["summary"] for detail in pages[filename].details]
            assert actual_details == expected["details"], "Rule drilldown mismatch"
    search_tables = []
    for filename in ("output-sections.html", "input-sections.html", "symbols.html", "segments.html"):
        search_tables.extend(pages[filename].tables)
    assert pages["search.html"].tables == search_tables, "Search loses or changes records"
    summary = pages["index.html"].tables[0]
    assert summary["headers"] == ["Section Type", "Size (Bytes)", "Share"]
    assert [row[:2] for row in summary["rows"]] == reference["summary"], "Summary byte totals mismatch"
    total = sum(int(row[1]) for row in reference["summary"])
    assert f"Total: {total} Bytes" in "".join(pages["index.html"].text), "Summary total mismatch"
    for row in summary["rows"]:
        share = float(row[2].removesuffix("%"))
        expected_share = 100 * int(row[1]) / total if total else 0
        assert math.isfinite(share) and abs(share - expected_share) <= 0.00501
    for actual, expected in zip(pages["linker-scripts.html"].details, reference["scripts"]):
        assert actual["summary"] == expected["path"]
        assert actual["contents"] == (expected["contents"] if expected["found"] else None)
    assert len(pages["linker-scripts.html"].details) == len(reference["scripts"])
    print(f"Dashboard data matches GUI: {cell_count} cells, all views, tooltips, charts, trees and drilldowns")


def create_fixture(kind, filename):
    import DMFXPy

    data = make_map_file(DMFXPy)
    if kind == "empty":
        data = DMFXPy.MapFile()
        data.strings = [""]
    elif kind == "zero":
        for field in ("outputSections", "inputSections", "resolvedSymbols", "segments"):
            records = list(getattr(data, field))
            for record in records:
                for name in ("output_section_size", "section_size", "symbol_size", "file_size", "memory_size"):
                    if hasattr(record, name):
                        setattr(record, name, 0)
            setattr(data, field, records)
    elif kind == "units":
        outputs = list(data.outputSections)
        for output, size in zip(outputs[1:], (1230, 1137, 1229, 1024, 2048, 4096)):
            output.output_section_size = size
            output.entry_size = 0
        data.outputSections = outputs
        data.outputSectionPaddings = []
    elif kind == "edges":
        strings = list(data.strings)
        strings[2] = '  .text<&"Ω>\n  '
        strings[7] = 'archive & Ω/lib<"complete>.a'
        strings[8] = 'member<&"Ω>.o'
        strings[13] = '<script>alert("dmfx<&>Ω")</script>'
        rule_names = [
            'KEEP(*(.text<&"Ω>)) #Rule 1, /linker "<&>.ld, [KEEP]',
            '*(.data) #Rule 2, /other.ld, [DEFAULT]',
            'unresolved <&> rule',
            'empty-output rule',
        ]
        first_rule_id = len(strings)
        strings.extend(rule_names)
        data.strings = strings
        data.rules = [make_rule(DMFXPy)] + [
            make_rule(DMFXPy, rule_id=rule_index + 1, output_section_id=section_id,
                      rule_string_id=first_rule_id + rule_index)
            for rule_index, section_id in enumerate((1, 2, 99, 0))
        ]
        outputs = list(data.outputSections)
        outputs[1].virtual_address = 0xFFFFFFFFFFFFFFF1
        outputs[1].physical_address = 0xFFFFFFFFFFFFFFF0
        outputs[1].output_section_size = 9007199254740993
        outputs[2].output_section_size = 9007199254740992
        data.outputSections = outputs
        inputs = list(data.inputSections)
        inputs[1].section_size = 9007199254740993
        inputs[1].linker_script_rule_id = 1
        inputs[2].linker_script_rule_id = 2
        inputs[3].linker_script_rule_id = 1
        data.inputSections = inputs
        symbols = list(data.resolvedSymbols)
        symbols[1].symbol_value = 0xFFFFFFFFFFFFFFF1
        symbols.append(make_symbol(DMFXPy, symbol_name_id=13, symbol_size=3,
                                    symbol_value=0xFFFFFFFFFFFFFFF2,
                                    input_section_id=1, input_file_id=2,
                                    is_function_type=True))
        data.resolvedSymbols = symbols
        files = list(data.linkerScriptFiles)
        files[0].file_path = '/build/<&"Ω>/linker.ld'
        files[0].file_contents = '\n<script>alert("dmfx<&>Ω")</script>\nSECTIONS {\n  .text : { *(.text) }\n}\n'
        data.linkerScriptFiles = files
    Path(filename).write_bytes(data.to_bytes())


def main():
    parser = argparse.ArgumentParser()
    subparsers = parser.add_subparsers(dest="command", required=True)
    create = subparsers.add_parser("create")
    create.add_argument("kind", choices=("edges", "empty", "zero", "units"))
    create.add_argument("filename")
    check = subparsers.add_parser("check")
    check.add_argument("directory")
    check.add_argument("reference")
    args = parser.parse_args()
    if args.command == "create":
        create_fixture(args.kind, args.filename)
    else:
        check_data(args.directory, args.reference)


if __name__ == "__main__":
    main()
