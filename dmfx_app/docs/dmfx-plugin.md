# DMFX Plugin

`DMFXPlugin` is an `ld.eld` linker plugin that records linker layout metadata
and writes a Bitsery-serialized DMFX binary map (`.map.bin`).

The generated `.map.bin` file is consumed by:

- `dmfx` (GUI)
- `dmfx-query` (CLI)
- `DMFXPy` / `dmfx.py` (Python)

## When To Use It

Use `DMFXPlugin` when you need linker-accurate relationships between output
sections, input sections, fragments, symbols, and segments. These relationships
are richer than ELF-only data.

## Build Requirements

Pass a valid toolchain root to CMake:

- `TOOLCHAIN_PATH=/path/to/toolchain`

Required toolchain contents:

- `include/ELD/PluginAPI`
- `lib` (linker/plugin runtime libraries)
- runtime tools used by your build (`hexagon-clang`, `ld.eld`)

Example configure + build:

```console
cmake -S /path/to/DMFX -B /path/to/build -G Ninja \
  -DTOOLCHAIN_PATH=/path/to/toolchain \
  -DDMFX_APP_ENABLE_SPHINX_DOCS=ON

ninja -C /path/to/build DMFXPlugin dmfx dmfx-query
```

## Plugin Configuration

`ld.eld` loads the plugin from a YAML config file:

```yaml
GlobalPlugins:
  - Type: LinkerPlugin
    Name: DMFXPlugin
    Library: DMFXPlugin
```

At link time:

- add `-L` for the directory containing `libDMFXPlugin.so`;
- pass `--plugin-config /path/to/dmfx.config`.

## End-to-End Generation Flow

1. Compile objects.
2. Link with plugin enabled.
3. Enable DMFX recording with `--dmfx`.
4. Request text map with `-Map`.
5. Confirm `.map.bin` exists.
6. Validate with CLI/Python/GUI.

Example:

```console
export BUILD=/path/to/build
export PLUGIN_DIR=${BUILD}/dmfx_plugin
export DMFX_CONFIG=/path/to/DMFX/test/Plugin/Inputs/dmfx.config

hexagon-clang -c main.c -o app.o
ld.eld app.o -L${PLUGIN_DIR} \
  --plugin-config ${DMFX_CONFIG} \
  --dmfx -Map app.map.txt -o app.elf

test -f app.map.bin
```

## Output Naming Rules

- `-o app.elf` -> `app.map.bin`
- `-o app.out` -> `app.out.map.bin`

The plugin derives output map name from link output path.

## Verify Output Quickly

CLI summary:

```console
dmfx-query --map-file app.map.bin --summary-only
```

Python header read:

```console
PYTHONPATH=/path/to/build/dmfx_plugin \
  python3 -c "import DMFXPy; print(DMFXPy.load_map_header('app.map.bin'))"
```

GUI load:

```console
dmfx --map-file app.map.bin --elf app.elf
```

## What Gets Recorded

When enabled, the plugin records:

- map header + string table;
- output sections + output-section padding;
- segments;
- input tables, input sections, and fragments;
- resolved symbols, common symbols, and trampolines;
- ELF type/flag lookup tables used by UI formatting.

These records allow cross-view drilldown from section-level summaries to
input-origin and symbol-level details.

### Segment Names and Mappings

Segment names are recorded from the ELD plugin API's
`eld::plugin::Segment::getName()` result. For a linker script with named
`PHDRS` entries, the `Segment` column shows those names. ELF program headers
without a linker-defined name have an empty segment name; DMFX does not invent
a name from the segment type. Use the `Type`, `Permissions`, and address
columns to identify unnamed segments.

Output-section membership is recorded through the reciprocal ELD segment API:
`eld::plugin::Segment::getOutputSections(...)`. The binary map stores both the
segment-to-output-section list and the matching output-section
`segment_id` list, which enables the Segments view and segment drilldown.

When ELD does not provide an output-section address directly, the plugin uses
the associated segment's address and offset to complete the recorded section
address. This preserves the address data needed by section, input-section, and
segment views without changing the source linker metadata.

### Validate a Generated Map

Start with a structural summary:

```console
dmfx-query --map-file app.map.bin --summary-only
```

For deeper validation in this repository, use the integrity utility with the
map alone or with the linked ELF:

```console
PYTHONPATH=/path/to/build/dmfx_plugin \
  python3 test/Utils/check_dmfx_map_integrity.py --map-file app.map.bin

PYTHONPATH=/path/to/build/dmfx_plugin \
  python3 test/Utils/check_dmfx_map_integrity.py \
    --map-file app.map.bin --elf app.elf
```

The loader bounds strings and containers during Bitsery deserialization and
rejects invalid record references, including bad string, segment,
output-section, input-section, symbol, padding, and trampoline IDs.

## Memory Regions

`MapFile.memoryRegions` records every evaluated linker-script `MEMORY` region
in declaration order, including unused and zero-length regions. Each record
contains `memory_region_name_id`, 64-bit `origin` and `length`, and
`attributes_id`. Name and attribute IDs index `MapFile.strings`. The attribute
string preserves the linker-script spelling and parentheses, including
inverted attributes such as `(!rx)`; regions without attributes reference the
empty string.

Plugin-generated maps reserve region index zero as an empty sentinel.
`OutputSection.memory_region_vma_id` and `memory_region_lma_id` index this
table; zero means no assigned region. `has_region` and `has_lma_region`
indicate nonzero VMA and LMA region IDs respectively. When ELD uses the VMA
region for the LMA, both IDs are equal. An explicit `AT(address)` without an
LMA region leaves the LMA region ID zero. `REGION_ALIAS` references resolve
to the original region rather than creating duplicate records.

The application's `MapData` loader also filters duplicate region records in
existing binary maps. Records with identical names, origins, lengths, and
attributes share the first record's ID, even when their string-table IDs
differ. Output-section VMA and LMA region IDs are remapped accordingly, and
the index-zero sentinel is preserved. Distinct regions with overlapping
addresses remain separate. Application views, `dmfx-query`, and the HTML
dashboard use this same normalized data; the source map file is not modified.

The plugin requires ELD's `LinkerWrapper::getMemoryRegions()` and
`OutputSection::getVMAMemoryRegion()` / `getLMAMemoryRegion()` APIs, plus the
`MemoryRegion` name, origin, length, and attribute accessors. Build against
matching ELD headers and runtime libraries that provide these APIs.

The binary schema now appends a memory-region table after the ELF type tables.
Rebuild the plugin and consumers together and regenerate existing binary maps
to use the updated schema.

## Common Problems

- `.map.bin` missing:
  - ensure both `--dmfx` and `-Map` are present.
- plugin not loaded:
  - verify `-L` points to `libDMFXPlugin.so` directory.
  - verify YAML `Library: DMFXPlugin` name.
- runtime linker/library errors:
  - verify toolchain runtime libraries are on `LD_LIBRARY_PATH` when needed.
- map loads but has fewer records than expected:
  - confirm link mode and objects are the intended build artifacts.
