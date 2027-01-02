# DMFXPy and dmfx.py

DMFX provides two Python-facing interfaces:

- `DMFXPy`: pybind11 extension module for direct record access.
- `dmfx.py`: Python report script built on top of `DMFXPy`.

Use `DMFXPy` for custom analysis, and `dmfx.py` for quick operator-facing
reports.

## DMFXPy at a Glance

`DMFXPy` exports schema-backed classes for map and ELF data, including:

- map records: `MapHeader`, `MemoryRegion`, `OutputSection`, `Rule`, `Segment`,
  `InputSection`, `Fragment`, `Symbol`, `CommonSymbol`, `Trampoline`, `LinkerScriptFile`,
  `MapFile`
- ELF records: `ELFOutputSectionInfo`, `ELFSymbolInfo`, `ELFProgramHeaderInfo`,
  `ELFTypes`
- enums: `SectionDescType`, `Constraint`, `RuleKind`

Many record classes include `to_bytes()` / `from_bytes(...)` helpers for
round-trip tests.

## Loaders

Map-file loaders (`path` is `.map.bin`):

- `load_full_map_file(path)` -> `MapFile`
- `load_map_file(path)` -> `(header, outputSections)` compatibility tuple
- `load_map_header(path)`
- `load_map_strings(path)`
- `load_output_sections(path)`
- `load_memory_regions(path)`
- `load_rules(path)`
- `load_segments(path)`
- `load_output_section_paddings(path)`
- `load_input_table_records(path)`
- `load_input_sections(path)`
- `load_fragments(path)`
- `load_resolved_symbols(path)`
- `load_common_symbols(path)`
- `load_trampolines(path)`
- `load_linker_script_files(path)`
- `load_elf_types(path)`

ELF loaders (`path` is `.elf`):

- `load_elf_map_file(path)`
- `load_elf_output_sections(path)`
- `load_elf_symbols(path)`
- `load_elf_program_headers(path)`

## Python Support

Building `DMFXPy` requires Python 3.11 or newer, matching development headers
and libraries, and a pybind11 version compatible with the selected Python.
The build enforces a minimum of Python 3.11 without an upper-version limit.
CMake discovers an available installation satisfying these requirements;
Python 3.11 is not specifically required when a newer compatible installation
is available.

To select an interpreter explicitly, pass its path when configuring:

```console
cmake -S /path/to/DMFX -B /path/to/build -G Ninja \
  -DTOOLCHAIN_PATH=/path/to/toolchain \
  -DPython3_EXECUTABLE=/path/to/python3.12
```

Python 3.12 is an example, not a required version. If using a virtual
environment, select its Python executable and install the Python dependencies
in that environment.

`DMFXPy` is a compiled extension tied to the Python major/minor version used
to build it. A Python 3.11 build cannot be imported by Python 3.12, or vice
versa. Reconfigure and rebuild when changing Python versions, and use the
selected interpreter for both imports and `dmfx.py`.

## Environment Setup

If Python cannot import `DMFXPy`, set `PYTHONPATH` to the directory
containing `DMFXPy*.so`:

```console
export PYTHONPATH=/path/to/build/dmfx_plugin:${PYTHONPATH}
/path/to/python3.12 -c "import DMFXPy; print(DMFXPy.__file__)"
```

Replace `/path/to/python3.12` with the interpreter selected at configure time.
For an installed build, point `PYTHONPATH` at the installed module directory
instead, such as `/path/to/install/plugin/lib`.

## Common Recipes

Read header and section count:

```python
import DMFXPy

m = DMFXPy.load_full_map_file("build/app.map.bin")
print(m.header.target_triple)
print(len(m.outputSections))
```

Resolve section names from string IDs:

```python
import DMFXPy

strings = DMFXPy.load_map_strings("build/app.map.bin")
sections = DMFXPy.load_output_sections("build/app.map.bin")
for s in sections[:10]:
    print(strings[s.output_section_name_id], s.output_section_size)
```

Inspect trampolines:

```python
import DMFXPy

for t in DMFXPy.load_trampolines("build/app.map.bin"):
    print(t.trampoline_symbol_id, t.target_symbol_id, t.output_section_id)
```

Inspect linker-script sources:

```python
import DMFXPy

for script in DMFXPy.load_linker_script_files("build/app.map.bin"):
    print(script.file_path, script.is_found)
```

Inspect ELF program headers:

```python
import DMFXPy

for ph in DMFXPy.load_elf_program_headers("build/app.elf"):
    print(ph.index, ph.type_name, ph.virtual_address)
```

Round-trip serialization helper:

```python
import DMFXPy

h = DMFXPy.MapHeader()
h.vendor_name = "example"
raw = h.to_bytes()
restored = DMFXPy.MapHeader()
restored.from_bytes(raw)
print(restored.vendor_name)
```

## dmfx.py Script

`dmfx.py` aggregates loaders, checks consistency against
`load_full_map_file()`, and prints a readable text report.

Synopsis:

```console
python3 dmfx.py [mapfile] [--map-file <path>] [--elf <path>] \
  [-o <path>] [--summary-only] [--max-items <count>]
```

Arguments/options:

- `mapfile`: positional binary map path (mutually exclusive with `--map-file`)
- `--map-file <path>`: binary map path
- `--elf <path>`: optional ELF path
- `-o <path>`, `--output <path>`: output file
- `--summary-only`: counts only
- `--max-items <count>`: per-category print cap (default `20`)

Examples:

```console
python3 dmfx.py build/app.map.bin
python3 dmfx.py build/app.map.bin --summary-only
python3 dmfx.py --map-file build/app.map.bin --elf build/app.elf --max-items 10
python3 dmfx.py --elf build/app.elf -o elf-summary.txt --summary-only
```

## Troubleshooting

- `ModuleNotFoundError: DMFXPy`:
  verify `PYTHONPATH` and that the interpreter's major/minor version matches
  the extension build.
- CMake cannot find a suitable Python installation:
  select Python 3.11+ with `Python3_EXECUTABLE` and install matching development
  headers/libraries and a compatible pybind11 package.
- `ImportError` mentioning an undefined C++ symbol:
  check that runtime library paths do not select an incompatible older libc++
  installation instead of the runtime matching the ELD toolchain.
- loader returns empty vectors unexpectedly:
  confirm input file path and that `.map.bin` generation succeeded.
- ELF loaders fail:
  verify the file is a valid ELF produced by your target toolchain.
