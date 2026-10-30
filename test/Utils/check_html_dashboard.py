import sys
from html.parser import HTMLParser
from pathlib import Path

from check_dmfx_complete import make_map_file


PAYLOAD = '<script>alert("dmfx<&>")</script>'
PAGES = {
    "index.html": "Summary",
    "output-sections.html": "Output Sections",
    "rules.html": "Rules",
    "input-sections.html": "Input Sections",
    "symbols.html": "Symbols",
    "segments.html": "Segments",
    "input-analysis.html": "Input Analysis",
    "search.html": "Search",
    "linker-scripts.html": "Linker Scripts",
}


class DashboardParser(HTMLParser):
    def __init__(self):
        super().__init__()
        self.tables = []
        self.links = []
        self.scripts = []
        self.table = None
        self.row = None
        self.cell = None

    def handle_starttag(self, tag, attrs):
        attributes = dict(attrs)
        if tag == "table":
            self.table = []
        elif tag == "tr":
            self.row = []
        elif tag in ("th", "td"):
            self.cell = ""
        elif tag == "a":
            self.links.append(attributes)
        elif tag == "script":
            self.scripts.append(attributes)

    def handle_endtag(self, tag):
        if tag in ("th", "td"):
            self.row.append(self.cell.strip())
            self.cell = None
        elif tag == "tr":
            self.table.append(self.row)
            self.row = None
        elif tag == "table":
            self.tables.append(self.table)
            self.table = None

    def handle_data(self, text):
        if self.cell is not None:
            self.cell += text


def create_fixture(filename):
    import DMFXPy

    map_data = make_map_file(DMFXPy)
    strings = list(map_data.strings)
    strings[13] = PAYLOAD
    map_data.strings = strings
    files = list(map_data.linkerScriptFiles)
    files[0].file_contents = PAYLOAD
    map_data.linkerScriptFiles = files
    Path(filename).write_bytes(map_data.to_bytes())


def check_dashboard(directory):
    directory = Path(directory)
    parsed_pages = {}
    for filename in PAGES:
        source = (directory / filename).read_text(encoding="utf-8")
        parser = DashboardParser()
        parser.feed(source)
        assert {link["href"] for link in parser.links} == set(PAGES), filename
        assert [link["href"] for link in parser.links if "aria-current" in link] == [filename]
        assert parser.scripts == [{"src": "dashboard.js", "defer": None}], filename
        assert '<nav aria-label="Views">' in source
        assert PAYLOAD not in source, filename
        parsed_pages[filename] = parser.tables
    assert (directory / "dashboard.css").is_file()
    assert (directory / "dashboard.js").is_file()
    output_rows = parsed_pages["output-sections.html"][0]
    assert len(output_rows) == 7
    assert output_rows[1][:3] == [".debug_info", "64", "0"]
    assert output_rows[2][:7] == [".text.hot", "48", "8", "PROGBITS", "0x100", "0x1000", "0x2000"]
    assert len(parsed_pages["input-sections.html"][0]) == 5
    symbol_rows = parsed_pages["symbols.html"][0]
    assert len(symbol_rows) == 6
    assert symbol_rows[1][:5] == [PAYLOAD, "16", "0x1004", "FUNC", "Global"]
    assert len(parsed_pages["segments.html"][0]) == 4
    rule_tables = parsed_pages["rules.html"]
    assert rule_tables[0][1] == [".text.hot", ".text.hot"]
    assert rule_tables[1][1] == [".text.input", "complete.o", "48"]
    assert rule_tables[2][1][:3] == [PAYLOAD, "16", "0x1004"]
    assert len(parsed_pages["search.html"]) == 4
    for index, filename in enumerate(("output-sections.html", "input-sections.html", "symbols.html", "segments.html")):
        assert parsed_pages["search.html"][index] == parsed_pages[filename][0]
    scripts = (directory / "linker-scripts.html").read_text(encoding="utf-8")
    assert "&lt;script&gt;" in scripts
    assert "Linker script contents unavailable." in scripts
    summary = parsed_pages["index.html"][0]
    assert sum(int(row[1]) for row in summary[1:]) == 224
    analysis = parsed_pages["input-analysis.html"]
    assert any(table[0][0] == "Input Section" and len(table) > 1 for table in analysis)
    assert any(table[0][0] == "Symbol" and len(table) > 1 for table in analysis)
    print("HTML dashboard checks passed")


if __name__ == "__main__":
    if sys.argv[1] == "create":
        create_fixture(sys.argv[2])
    else:
        check_dashboard(sys.argv[2])
