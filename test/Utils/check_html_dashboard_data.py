# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import argparse
import json
import math
import re
from collections import Counter
from html.parser import HTMLParser
from pathlib import Path

from check_html_dashboard import CDN_SCRIPTS, PAGES
from check_dmfx_complete import make_input_table, make_map_file, make_output_section, make_rule, make_symbol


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
                "input_paths": [],
                "row_count": self.row_count,
            }
        elif tag == "thead":
            self.in_header = True
        elif tag == "tr":
            self.row = []
            self.tips = []
            self.row_paths = json.loads(attributes.get("data-input-paths", "[]"))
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
            node = {"text": attributes["data-name"], "bytes": attributes["data-size"],
                    "path": attributes["data-path"],
                    "regions": json.loads(attributes.get("data-region-usage", "[]")),
                    "children": []}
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
                self.table["input_paths"].append(self.row_paths)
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
        expected_scripts = [{"src": "dashboard.js", "defer": None}]
        expected_assets = ["dashboard.css", "dashboard.js"]
        if filename == "index.html":
            expected_scripts.insert(0, CDN_SCRIPTS["chart"])
            expected_assets.insert(1, CDN_SCRIPTS["chart"]["src"])
            assert parser.tags.count("canvas") == 1
        elif filename == "input-analysis.html":
            libraries = [CDN_SCRIPTS[name] for name in ("jquery", "jstree")]
            expected_scripts[:0] = libraries
            expected_assets[1:1] = [script["src"] for script in libraries]
            assert "canvas" not in parser.tags
        else:
            assert "canvas" not in parser.tags
        assert parser.scripts == expected_scripts, filename
        assert parser.assets == expected_assets, filename
        for asset in parser.assets:
            if not asset.startswith("https://"):
                assert (directory / asset).is_file(), (filename, asset)
        assert "img" not in parser.tags, "An escaped payload became HTML"
        for table in parser.tables:
            assert all(len(row) == len(table["headers"]) for row in table["rows"]), filename
            if table["row_count"] is not None:
                assert table["row_count"] == f'{len(table["rows"])} rows', filename
        pages[filename] = parser
    for name in ("chart.umd.min.js", "jquery.min.js", "jstree.min.js", "third-party-licenses.txt"):
        assert not (directory / name).exists(), name
    return pages


def canonical_table(table):
    return {key: table[key] for key in ("title", "headers", "rows", "tooltips")}


def tree_without_sizes(nodes):
    return [{"text": node["text"], "children": tree_without_sizes(node["children"])} for node in nodes]


def normalized_input_path(archive, filename):
    archive = archive.replace("\\", "/")
    filename = filename.replace("\\", "/")
    if archive and filename.startswith("/"):
        filename = filename.rsplit("/", 1)[-1]
    def normalize_parts(path):
        parts = []
        for part in path.split("/"):
            if not part or part == ".":
                continue
            if part == "..":
                if parts and not parts[-1].endswith(":"):
                    parts.pop()
            else:
                parts.append(part)
        return parts

    parts = normalize_parts(archive) + normalize_parts(filename)
    return "/" + "/".join(parts) if parts else ""


def check_tree_sizes(nodes, input_rows, prefix=()):
    for node in nodes:
        assert node["text"] not in (".", ".."), node
        path = (*prefix, node["text"])
        assert node["path"] == "/" + "/".join(path), node
        expected = 0
        for row in input_rows:
            parts = tuple(part for part in normalized_input_path(*row[:2]).split("/") if part)
            if parts[:len(path)] == path:
                expected += int(row[2])
        assert int(node["bytes"]) == expected, (path, node["bytes"], expected)
        check_tree_sizes(node["children"], input_rows, path)


def memory_section_rows(sections):
    return [[section['name'], section['type'], section['mapping'],
             hex(int(section['vma'])), hex(int(section['lma'])), section['size'],
             section['size'] if section['counted'] else '0']
            for section in sections]


def check_memory_reports(page, reference):
    summary = page.tables[0]
    assert summary['headers'] == [
        'Memory Region', 'Attributes', 'Origin', 'Capacity (Bytes)',
        'Used (Bytes)', 'Free (Bytes)', 'Used (%)', 'Overflow (Bytes)',
        'Mapped Sections']
    assert len(summary['rows']) == len(reference['regions'])
    expected_table_count = 1 + 2 * len(reference['regions']) + bool(reference['unmapped'])
    assert len(page.tables) == expected_table_count
    maximum = (1 << 64) - 1
    types = ['Code', 'Data', 'BSS', 'Read Only', 'Debug', 'No Alloc', 'Ignore']
    for index, region in enumerate(reference['regions']):
        row = summary['rows'][index]
        assert row[:6] == [region['name'], region['attributes'],
                           hex(int(region['origin'])), region['capacity'],
                           region['used'], region['free']]
        assert row[7:] == [region['overflow'], str(len(region['sections']))]
        capacity, used = int(region['capacity']), int(region['used'])
        percentage = 100 * used / capacity if capacity else 0
        assert math.isfinite(float(row[6]))
        assert math.isclose(float(row[6]), percentage, rel_tol=1e-14, abs_tol=0.00501)
        assert int(region['free']) == max(0, capacity - used)
        assert int(region['overflow']) == max(0, used - capacity)
        counted = sum(int(section['size']) for section in region['sections']
                      if section['counted'])
        assert used == min(maximum, counted), region
        breakdown = page.tables[1 + 2 * index]
        assert breakdown['title'] == region['name'] + ' Usage by Type'
        assert [entry[0] for entry in breakdown['rows']] == types
        assert breakdown['headers'] == ['Section Type', 'Used (Bytes)', 'Share of Used (%)']
        for entry in breakdown['rows']:
            size = int(region['types'].get(entry[0], '0'))
            assert int(entry[1]) == size
            assert abs(float(entry[2]) - (100 * size / used if used else 0)) <= 0.00501
        assert min(maximum, sum(int(entry[1]) for entry in breakdown['rows'])) == used
        sections = page.tables[2 + 2 * index]
        assert sections['title'] == region['name'] + ' Output Sections'
        assert sections['headers'] == [
            'Output Section', 'Section Type', 'Mapping', 'VMA', 'LMA',
            'Size (Bytes)', region['name'] + ' Size (Bytes)']
        sorted_sections = sorted(region['sections'],
                                 key=lambda section: int(section['size']),
                                 reverse=True)
        assert sections['rows'] == memory_section_rows(sorted_sections)
    if reference['unmapped']:
        assert page.tables[-1]['title'] == 'Unmapped Output Sections'
        assert page.tables[-1]['rows'] == memory_section_rows(reference['unmapped'])
    if not reference['regions']:
        assert 'No memory regions are recorded' in ''.join(page.text)


def check_memory_usage_display(text, size, capacity):
    display = re.fullmatch(r'([0-9,.]+)(B|KB|MB|GB|TB) \| ([0-9.]+)%', text)
    assert display, text
    factors = {'B': 1, 'KB': 1024, 'MB': 1024 ** 2,
               'GB': 1024 ** 3, 'TB': 1024 ** 4}
    assert math.isclose(float(display[1].replace(',', '')),
                        size / factors[display[2]],
                        rel_tol=1e-14, abs_tol=0.00501), text
    percentage = 100 * size / capacity if capacity else 0
    assert math.isclose(float(display[3]), percentage,
                        rel_tol=1e-14, abs_tol=0.00501), text


def check_input_memory_usage(tables, reference):
    regions = reference['regions']
    contributions = [{} for region in regions]
    mappings = {}
    for region_index, region in enumerate(regions):
        for section in region['sections']:
            if section['counted']:
                mappings.setdefault(int(section['id']), []).append(region_index)
    maximum = (1 << 64) - 1
    for section in reference['input_sections']:
        input_id = int(section['input'])
        if (not section['allocated'] or section['discarded'] or
                not 0 < input_id < len(reference['inputs'])):
            continue
        for region_index in mappings.get(int(section['output']), []):
            totals = contributions[region_index]
            totals[input_id] = min(maximum, totals.get(input_id, 0) + int(section['size']))
    expected = Counter(
        (input_file['archive'], input_file['file'],
         tuple(totals.get(input_id, 0) for totals in contributions))
        for input_id, input_file in enumerate(reference['inputs'])
        if input_file['archive'] or input_file['file'])
    actual = Counter()
    for table in tables:
        if table['title'] not in {'Archive Inputs', 'Object File Inputs'}:
            continue
        assert table['headers'][5:] == [region['name'] for region in regions]
        for row, tooltips in zip(table['rows'], table['tooltips']):
            sizes = []
            for column, region in enumerate(regions, 5):
                size = int(tooltips[column].removesuffix(' Bytes').replace(',', ''))
                sizes.append(size)
                check_memory_usage_display(row[column], size, int(region['capacity']))
            actual[(row[0], row[1], tuple(sizes))] += 1
    assert actual == expected, f"Input memory contributions differ: {actual} != {expected}"
    return contributions


def check_tree_memory_usage(nodes, reference, contributions):
    for node in nodes:
        assert [usage['name'] for usage in node['regions']] == [
            region['name'] for region in reference['regions']]
        input_ids = [input_id for input_id, input_file in enumerate(reference['inputs'])
                     if (path := normalized_input_path(input_file['archive'], input_file['file']))
                     and (path == node['path'] or path.startswith(node['path'] + '/'))]
        for usage, region, totals in zip(node['regions'], reference['regions'], contributions):
            expected = min((1 << 64) - 1, sum(totals.get(input_id, 0) for input_id in input_ids))
            assert int(usage['bytes']) == expected, (node['path'], usage, expected)
            assert int(usage['tooltip'].removesuffix(' Bytes').replace(',', '')) == expected
            check_memory_usage_display(usage['text'], expected, int(region['capacity']))
        check_tree_memory_usage(node['children'], reference, contributions)


def check_data(directory, reference_path):
    pages = parse_dashboard(directory)
    reference = json.loads(Path(reference_path).read_text(encoding="utf-8"))
    check_memory_reports(pages['memory-reports.html'], reference['memory_reports'])
    cell_count = 0
    for filename, expected in reference["pages"].items():
        actual_tables = pages[filename].tables
        if filename == "index.html":
            actual_tables = actual_tables[1:]
        actual = [canonical_table(table) for table in actual_tables]
        if filename == "input-analysis.html":
            contributions = check_input_memory_usage(actual_tables, reference['memory_reports'])
            check_tree_memory_usage(pages[filename].tree, reference['memory_reports'], contributions)
            actual = [
                {key: ([row[:5] for row in value] if key in ('rows', 'tooltips')
                       else value[:5] if key == 'headers' else value)
                 for key, value in table.items()}
                if table['title'] in {'Archive Inputs', 'Object File Inputs'} else table
                for table in actual]
            titles = [table["title"] for table in actual_tables]
            assert titles.index("Symbols") < titles.index("Input Sections"), \
                "Input symbols must precede input sections"
            input_titles = {"Archive Inputs", "Object File Inputs"}
            assert all(table["rows"] for table in actual_tables
                       if table["title"] in input_titles), "Empty input table"
            actual = Counter(json.dumps(table, sort_keys=True) for table in actual)
            expected_tables = Counter(json.dumps(table, sort_keys=True)
                                      for table in expected["tables"]
                                      if table["title"] not in input_titles or table["rows"])
        else:
            expected_tables = expected["tables"]
        assert actual == expected_tables, f"{filename}: GUI table mismatch\n{actual}\n{expected_tables}"
        cell_count += sum(len(row) for table in actual_tables for row in table["rows"])
        if filename == "rules.html":
            rules = actual_tables[0]
            assert all("#Rule " not in tips[1] for tips in rules["tooltips"]), \
                "Rule number remains in tooltip"
            assert all(
                ", Origin:Internal-LinkerScript" not in tips[1]
                for tips in rules["tooltips"]
            ), "Internal linker script rule row"
            count_column = rules["headers"].index("Matched Sections")
            matched_tables = [table for table in actual_tables
                              if table["title"] == "Matched Input Sections"]
            assert len(rules["rows"]) == len(matched_tables)
            for row, matched in zip(rules["rows"], matched_tables):
                assert row[0].strip() or row[1].strip(), "Empty placeholder rule row"
                assert int(row[count_column].replace(",", "")) == len(matched["rows"]), row
        if "tree" in expected:
            assert tree_without_sizes(pages[filename].tree) == expected["tree"], "Input tree hierarchy mismatch"
            output_paths = {}
            for table in actual_tables:
                if "Input File" not in table["headers"] or "Archive" not in table["headers"]:
                    continue
                input_column = table["headers"].index("Input File")
                archive_column = table["headers"].index("Archive")
                for row, paths in zip(table["rows"], table["input_paths"]):
                    path = normalized_input_path(row[archive_column], row[input_column])
                    assert paths == ([path] if path else []), "Input drilldown path mismatch"
                    if table["headers"][0] == "Input Section" and path:
                        output_name = row[table["headers"].index("Output Section")]
                        output_paths.setdefault(output_name, set()).add(path)
            for table in actual_tables:
                if table["headers"][0] == "Output Section":
                    for row, paths in zip(table["rows"], table["input_paths"]):
                        assert set(paths) == output_paths.get(row[0], set()), "Output drilldown associations mismatch"
            input_rows = [[row[0], row[1], tip[2].removesuffix(" Bytes").replace(",", "")]
                          for table in actual_tables
                          if table["title"] in ("Archive Inputs", "Object File Inputs")
                          for row, tip in zip(table["rows"], table["tooltips"])]
            check_tree_sizes(pages[filename].tree, input_rows)
        if "details" in expected:
            actual_details = [detail["summary"] for detail in pages[filename].details]
            assert actual_details == expected["details"], "Rule drilldown mismatch"
    search_tables = []
    for filename in ("output-sections.html", "input-sections.html", "symbols.html", "segments.html"):
        search_tables.extend(pages[filename].tables)
    assert pages["search.html"].tables == search_tables, "Search loses or changes records"
    summary = pages["index.html"].tables[0]
    assert summary["headers"] == ["Section Type", "Size (Bytes)", "Share"]
    expected_summary = reference["summary"]
    assert [row[:2] for row in summary["rows"]] == expected_summary, "Summary byte totals mismatch"
    total = sum(int(row[1]) for row in expected_summary)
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
        strings = list(data.strings)
        strings.append(".rela.text")
        data.strings = strings
        outputs.append(make_output_section(DMFXPy, output_section_name_id=len(strings) - 1,
                                           output_section_size=2048, output_section_type=4))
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
            '*(Internal-LinkerScript) #Rule 3, /user.ld, [DEFAULT]',
            'empty-output rule',
            '*(.internal) #Rule 5, Internal-LinkerScript (Implicit rule inserted by Linker)',
            '*(.internal.exact) #Rule 6, Internal-LinkerScript, [DEFAULT]',
        ]
        first_rule_id = len(strings)
        strings.extend(rule_names)
        data.strings = strings
        data.rules = [make_rule(DMFXPy)] + [
            make_rule(DMFXPy, rule_id=rule_index + 1, output_section_id=section_id,
                      rule_string_id=first_rule_id + rule_index)
            for rule_index, section_id in enumerate((1, 2, 99, 0, 1, 0))
        ] + [make_rule(DMFXPy, rule_id=7, output_section_id=0, rule_string_id=0)]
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
        for input_index in range(32):
            section = DMFXPy.InputSection()
            section.input_file_id = 2
            section.linker_script_rule_id = 7
            inputs.append(section)
        for rule_id in (5, 6):
            section = DMFXPy.InputSection()
            section.input_section_id = 1
            section.input_file_id = 2
            section.section_size = 4
            section.elf_section_type = 1
            section.linker_script_rule_id = rule_id
            inputs.append(section)
        data.inputSections = inputs
        input_files = list(data.inputTableRecords)
        input_files[2].input_file_size = 9007199254740993
        input_files.append(make_map_file(DMFXPy).inputTableRecords[2])
        input_files[-1].input_file_size = 1
        input_files.append(make_input_table(DMFXPy, member_or_object_file_id=8, input_file_size=12))
        data.inputTableRecords = input_files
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
