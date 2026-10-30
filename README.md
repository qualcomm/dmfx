# DMFX

DMFX is an application suite for exploring, validating, and automating
build analysis. It combines an interactive desktop UI,
command-line tools, an ELD linker plugin, a C++ data API, and Python bindings
around a shared binary-map schema and linker map, archive, and ELF files.

## What DMFX Provides

- **Interactive map exploration** — Inspect output sections, input sections,
  symbols, segments, linker-script rules, linker-script files, padding, and
  memory layout in views.
- **Input analysis** — Browse archive/object/member relationships and trace
  how input files, sections, and symbols contribute to the final image.
- **Offline HTML dashboards** — Export the built-in views with `--dashboard`
  for browser-based inspection and sharing, without starting the GUI.
- **ELF inspection** — Read ELF sections, symbols, and program headers, and
  combine ELF metadata with binary-map information.
- **Build comparison** — Compare two map files or ELF inputs to identify size
  and layout changes between builds.
- **Linker integration** — Generate DMFX binary maps from ELD through the
  `DMFXPlugin` linker plugin.
- **Automation-friendly tools** — Convert ELD and GNU ld.bfd text maps,
  query maps deterministically, and consume map data from C++ or Python.
- **Actionable diagnostics** — Emit structured diagnostics with severity,
  category, source context, stable error codes, and key/value fields.

## Supported Inputs

The `dmfx` UI and `dmfx-query` command support these input workflows:

| Input | Purpose |
| --- | --- |
| `--map-file <path>` | Read a DMFX Bitsery binary map; archive payloads are also supported. |
| `--text-map <path>` | Convert and inspect an ELD text map. |
| `--gnu-map <path>` | Convert and inspect a GNU ld.bfd map. |
| `--archive <path>` | Inspect ELF members, sections, and symbols in a static archive. |
| `--elf <path>` | Inspect ELF metadata directly. |

Input failures identify the affected option and distinguish missing files from
invalid or unreadable content.

In `Release` builds, debug, info, and warning log messages are suppressed.
Other build configurations (including `Debug` and `RelWithDebInfo`) emit these
messages subject to Qt logging-category filters. Critical and fatal diagnostics
remain enabled in every build configuration.

## Tools

### `dmfx`

Launches the GUI application. Use it to navigate summaries, section and symbol
tables, linker-script data, input-analysis trees, search, and build diffs.

```console
dmfx --map-file build/app.map.bin
dmfx --map-file build/app.map.bin --elf build/app.elf
dmfx --gnu-map build/app.map --input-analysis
```

Export an offline dashboard instead of launching the GUI:

```console
dmfx --dashboard --map-file build/app.map.bin
```

Open `dmfx_app.map.bin_dashboard/index.html` in the current working directory.
The left navigation includes Summary, Output Sections, Rules, Input Sections,
Symbols, Segments, Input Analysis, Search, and Linker Scripts. Dashboard export
also supports text maps, GNU maps, ELF files, and archives. See
[Offline HTML Dashboard](dmfx_app/docs/dashboard.md) for naming, interactions,
and supported options.

### `dmfx-query`

Produces deterministic text reports for CI, scripts, and validation tools.

```console
dmfx-query --map-file build/app.map.bin --summary-only
dmfx-query --elf build/app.elf
dmfx-query --archive build/libapp.a
```

### `text2binarymap`

Converts ELD text maps and GNU ld.bfd maps to the shared DMFX binary format.

```console
text2binarymap --text-map build/app.map
text2binarymap --gnu-map build/app.gnu.map -o build/app.map.bin
```

### `DMFXPlugin`

The ELD plugin records linker output into a DMFX binary map during the link.
It captures map records including output sections, inputs, symbols, rules,
segments, trampolines, common symbols, map-header data, and linker-script
files where the linker provides them.

### APIs

- **C++:** `MapData` provides typed access to map records, derived views, ELF
  metadata, input analysis, and diff helpers.
- **Python:** `DMFXPy` and `dmfx.py` support scripting and integration with
  analysis pipelines.

## Build Prerequisites

- **Build tools:** CMake 3.25 or newer, Ninja, and a C++17 compiler.
- **LLVM development toolchain:** LLVM headers, libraries, CMake package files,
  and `FileCheck`. The LLVM installation must provide `LLVMObject`; using the
  Clang compiler from that LLVM installation lets CMake locate it automatically.
- **ELD/LLVM toolchain:** A compatible toolchain root containing
  `include/ELD/PluginAPI`, `lib`, and the linker tools used by the target build,
  such as `ld.eld` and `hexagon-clang`. Pass this root as `TOOLCHAIN_PATH`.
- **Qt 6 development libraries:** `Core`, `Widgets`, `Charts`, and
  `Core5Compat`. On Debian/Ubuntu systems these are typically supplied by
  `qt6-base-dev`, `qt6-charts-dev`, and `qt6-5compat-dev`.
  When using the prebuilt Linux Qt SDK instead, install `libgl1-mesa-dev` and
  `libegl1-mesa-dev` as well: Qt's CMake packages require the system OpenGL/EGL
  development headers and linker libraries, not just their runtime packages.
- **Bitsery headers**
- **Python bindings:** Python 3.11 or newer, matching development headers and
  libraries, and a compatible pybind11 installation with CMake package files
  (`pybind11Config.cmake`).

Optional tooling:

- LLVM `lit` is required to run the `check-dmfx` test target.
- Sphinx and MyST Parser are required only when configuring with
  `DMFX_APP_ENABLE_SPHINX_DOCS=ON`.

## Build

DMFX uses CMake and Ninja. The project builds the ELD plugin alongside the
application tools, so configuration requires the matching ELD/LLVM toolchain
path.

```console
cmake -S . -B build -G Ninja \
  -DTOOLCHAIN_PATH=/path/to/eld-toolchain
cmake --build build
```

See the plugin documentation for complete toolchain and plugin setup details.

CMake discovers an available Python 3.11+ installation. To select a specific
interpreter, pass `-DPython3_EXECUTABLE=/path/to/python3.12` when configuring.
Use the same Python major/minor version to build and import `DMFXPy`; rebuild
the extension when switching versions. See [Python Tools](dmfx_app/docs/python-tools.md)
for setup and import checks.

## Test

Run the DMFX lit suite from an existing build directory:

```console
cmake --build build --target check-dmfx
```

The suite covers the GUI test hooks, HTML dashboard data and browser behavior,
map conversion, ELF and archive readers,
plugin map generation, the C++ and Python APIs, diagnostics, and integrity
validation.

Dashboard tests compare exported values against independently loaded GUI
tables, including headers, tooltips, charts, trees, and rule drilldowns. Browser
checks run when Chrome or Chromium is available; otherwise that lit test is
marked unsupported.

## Prerequisites to Launch DMFX on Windows

Use windeployqt with dmfx executable to gather and install all qt dependencies.

```console
windeployqt <path_to_dmfx.exe>
```

## Documentation

Detailed guides are available under `dmfx_app/docs/`:

Build the HTML documentation by enabling Sphinx during configuration, then
running the `dmfx-docs` target:

```console
ninja -C /path/to/build dmfx-docs
```

- `index.md` — documentation entry point
- `views-and-features.md` — UI views and launch modes
- `dashboard.md` — offline HTML export with `--dashboard`
- `dmfx-plugin.md` — ELD plugin setup and generated records
- `dmfx-query.md` — query-tool usage and output
- `text2binarymap.md` — text-map conversion workflow
- `python-tools.md` — Python bindings and scripts
- `mapdata-cxx-api.md` — C++ `MapData` API

## License

Licensed under [BSD 3-Clause-Clear License](LICENSE)
