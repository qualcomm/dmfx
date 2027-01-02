# dmfx-query

`dmfx-query` is a deterministic CLI inspector for DMFX map/ELF inputs.
It uses the same `MapData` read path as the GUI, making it suitable for CI,
debugging, and reproducible reports.

## Quick Start

```console
dmfx-query --map-file build/app.map.bin --summary-only
```

Use `--summary-only` for stable counts and section presence checks in
automation.

## Synopsis

```console
dmfx-query [--map-file <path>] [--text-map <path>] [--gnu-map <path>] [--archive <path>] [--elf <path>] [-o <path>] [--summary-only]
```

## Options

- `--map-file <path>`: inspect a Bitsery map file.
- `--text-map <path>`: convert an ELD text map, then inspect generated `.bin`.
- `--gnu-map <path>`: convert a GNU ld.bfd map, then inspect generated `.bin`.
- `--archive <path>`: inspect a static archive (`.a`) by synthesizing map-like records.
- `--elf <path>`: enrich report with ELF sections/symbols/program headers.
- `-o <path>`, `--output <path>`: write report to file.
- `--summary-only`: print counts/headings without per-entry dumps.
- `-h`, `--help`: show usage.

## Validation Rules

- at least one input is required;
- `--map-file`, `--text-map`, `--gnu-map`, and `--archive` are mutually exclusive;
- unknown flags fail with usage error;
- missing flag values fail with usage error;
- `-o` cannot name an input file, the binary map converted from it, or a
  fallback or companion file that is loaded with it, such as `app.map.bin` for
  `--map-file app.map`. The output file is opened only after the input has
  loaded, so a failed read keeps an existing file.

Exit codes:

- `0`: success.
- `1`: runtime failure (load/convert/output).
- `2`: command-line usage error.

## Input Resolution Behavior

- with `--text-map` / `--gnu-map`, conversion runs first (same pipeline as `text2binarymap`);
- with `--archive`, archive members are converted to in-memory map schema records;
- with `--elf` only, loader still attempts sibling `.bin` discovery;
- with map + ELF together, report includes both map and ELF sections.

## Report Structure

Report sections are emitted in deterministic order:

1. `Query Request`
2. map records (header, strings, sections, symbols, input records, etc.)
3. ELF records (sections, symbols, program headers)
4. `Query Complete`

In `--summary-only` mode, each section reports counts only.

`Map Memory Regions` includes each region's name, 64-bit origin and length,
raw attribute string, and string-table IDs. Output-section records contain
VMA and LMA IDs into the memory-region table; zero means no region. The
plugin's empty sentinel is included in the reported region count.

## Practical Commands

Map-only full dump:

```console
dmfx-query --map-file build/app.map.bin
```

Map + ELF summary:

```console
dmfx-query --map-file build/app.map.bin --elf build/app.elf --summary-only
```

Convert-and-query ELD text map:

```console
dmfx-query --text-map build/app.map
```

Convert-and-query GNU map:

```console
dmfx-query --gnu-map build/app.gnu.map
# Creates build/app.gnu.map.bin
```

Archive synthesis query:

```console
dmfx-query --archive build/libapp.a
```

Write output to file:

```console
dmfx-query --map-file build/app.map.bin -o app.dmfx.txt
```

## CI Pattern

Recommended CI contract:

1. run with `--summary-only`;
2. save output artifact;
3. compare counts/sections across baseline and candidate builds.

This catches structural drift quickly without parsing the full verbose output.

## Example Output (Summary Mode)

```text
==================== Query Request ====================
  map_file_option              : build/app.map.bin
  elf_option                   : build/app.elf
  output_option                : <stdout>
  summary_only                 : true

==================== Map Output Sections ====================
  output_section_count         : 42

==================== ELF Symbols ====================
  elf_symbol_count             : 1280
```
