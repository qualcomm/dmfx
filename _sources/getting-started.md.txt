# Getting Started

This page gives a practical first run for DMFX: build, generate data,
inspect results.

The build and analysis shell examples below use a Linux/POSIX environment;
the Windows deployment example uses PowerShell. Replace the absolute placeholder
paths with your local installations.

## What You Get

After this workflow you will have:

- a generated DMFX binary map (`.map.bin`);
- an ELF (`.elf` or equivalent);
- a GUI session (`dmfx`) with loaded data;
- an optional offline HTML dashboard (`dmfx --dashboard`);
- a CLI report (`dmfx-query`);
- a Python read path (`DMFXPy`).

## Prerequisites

- CMake 3.25 or newer, Ninja, and a host Clang compiler with C++17 support
  and matching C++ standard library development files (the Unix build uses
  Clang-specific compiler flags)
- LLVM development headers/libraries, CMake package files providing
  `LLVMObject`, and `FileCheck`. Using the Clang compiler from that LLVM
  installation gives CMake a hint for locating its package files.
- Qt 6 `Core`, `Widgets`, `Charts`, and `Core5Compat` development packages
  (`qt6-base-dev`, `qt6-charts-dev`, and `qt6-5compat-dev` on Debian/Ubuntu)
- Bitsery headers at `/opt/bitsery/include` on Linux (the top-level CMake
  project currently sets this include path directly)
- A compatible ELD toolchain root containing `include/ELD/PluginAPI` and
  `lib`, plus the tools to generate a binary map:
  - `hexagon-clang`
  - `ld.eld`
- Python 3.11 or newer, matching development headers/libraries, and a compatible
  pybind11 installation with CMake package files (`pybind11Config.cmake`) for
  `DMFXPy`: 3.0.3 or newer, or a compatible 2.x release.
  Versions 3.0.0 through 3.0.2 leak Python binding objects and are
  rejected. Pass `-Dpybind11_DIR=<package>/share/cmake/pybind11` to select a
  package explicitly instead of discovering `pybind11-config` on `PATH`.
- GoogleTest for the C++ test binaries: an installed CMake package or source
  tree, or HTTPS access to GitHub for CMake's pinned 1.17.0 download. See
  [Building and Testing](testing.md) for online and offline setup.

Optional tooling:

- LLVM `lit` for the `check-dmfx` test target.
- Chrome or Chromium for the dashboard browser tests; those checks are marked
  unsupported when neither browser is available.
- Sphinx and MyST Parser for documentation builds; install
  `dmfx_app/docs/requirements.txt`.

Use a host compiler, not `hexagon-clang`, to build DMFX. The host LLVM
installation and the ELD toolchain can be separate. The ELD plugin API headers
must support the features used by this DMFX checkout and match the ELD runtime
libraries; an older installed toolchain may not be compatible. The linker plugin
must use a C++ standard library compatible with the ELD runtime; see
[DMFX Plugin](dmfx-plugin.md) for plugin-specific setup. For a non-system Qt
installation, pass its installation prefix through `CMAKE_PREFIX_PATH`. A
prebuilt Linux Qt SDK also needs the system OpenGL/EGL development packages
(`libgl1-mesa-dev` and `libegl1-mesa-dev` on Debian/Ubuntu).

## 1. Configure and Build

DMFX uses CMake and Ninja. The project builds the ELD plugin alongside the
application tools, Python extension, and C++ test binaries, so configuration
requires the matching ELD toolchain path.

```console
cmake -S /path/to/DMFX -B /path/to/build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=/path/to/host-llvm/bin/clang \
  -DCMAKE_CXX_COMPILER=/path/to/host-llvm/bin/clang++ \
  -DLLVM_DIR=/path/to/host-llvm/lib/cmake/llvm \
  -DTOOLCHAIN_PATH=/path/to/eld-toolchain \
  -DCMAKE_PREFIX_PATH=/path/to/qt6

cmake --build /path/to/build
```

`LLVM_DIR` is the directory containing `LLVMConfig.cmake`; it is not the LLVM
installation root. Omit `CMAKE_PREFIX_PATH` when Qt is already discoverable in
system locations. `FileCheck` must be available in the LLVM tools directory or
on `PATH`. Configuration also sets up GoogleTest even when building only the
application targets; use the offline options in [Building and Testing](testing.md)
if GitHub is unavailable.

CMake selects an available Python 3.11+ interpreter with matching development
files. To choose one explicitly, add
`-DPython3_EXECUTABLE=/path/to/python3.12` to the configure command. Run
`DMFXPy` and `dmfx.py` with the same Python major/minor version used for the
build; rebuild `DMFXPy` when changing versions. See [Python Tools](python-tools.md)
for setup and import checks.

The executables are built under `dmfx_app/tools`, and the linker plugin and
Python extension under `dmfx_plugin`; they are not automatically added to your
shell's search paths. Set up the later examples with:

```console
export BUILD=/path/to/build
export TOOLCHAIN=/path/to/eld-toolchain
export PATH="${BUILD}/dmfx_app/tools:${TOOLCHAIN}/bin:${PATH}"
```

### Run Tests (Optional)

Run the DMFX lit suite from the configured build directory:

```console
cmake --build /path/to/build --target check-dmfx
```

The suite covers the GUI test hooks, HTML dashboard data and browser behavior,
map conversion, ELF and archive readers, plugin map generation, the C++ and
Python APIs, diagnostics, and integrity validation.

Dashboard tests compare exported values against independently loaded GUI tables,
including headers, tooltips, charts, trees, and rule drilldowns. Browser checks
run when Chrome or Chromium is available; otherwise that lit test is marked
unsupported. See [Building and Testing](testing.md) for test filtering,
sanitizers, and coverage.

### Build the Documentation (Optional)

The main configure command leaves documentation disabled. To include it,
install `dmfx_app/docs/requirements.txt` in a Python environment, put that
environment's `sphinx-build` on `PATH`, and add
`-DDMFX_APP_ENABLE_SPHINX_DOCS=ON` to the configure command. Then run:

```console
cmake --build /path/to/build --target dmfx-docs
```

This writes HTML to `/path/to/build/dmfx_app/docs/html`.

For a documentation-only build, no GoogleTest, Qt, LLVM, ELD, Bitsery, or compiled
`DMFXPy` installation is needed. Install CMake 3.25+, Python 3.11+ with venv
support, and Ninja, then use an isolated Python environment and the standalone
documentation CMake project:

```console
python3.11 -m venv /path/to/docs-venv
. /path/to/docs-venv/bin/activate
python -m pip install -r dmfx_app/docs/requirements.txt
cmake -S dmfx_app/docs -B /path/to/docs-build -G Ninja \
  '-DDMFX_DOCS_SPHINX_OPTIONS=-W;--keep-going'
cmake --build /path/to/docs-build --target dmfx-docs
```

Run these commands from the repository root. The HTML site is written to
`/path/to/docs-build/html`. You can use `python3.12` or another Python 3.11+
interpreter instead of `python3.11`. The `.github/workflows/docs.yml` workflow
follows this standalone path on Ubuntu 24.04 with Python 3.12, uploads
diagnostic logs, and force-pushes the HTML site to the `documentation` branch.

## 2. Prepare Plugin Configuration

Create a plugin config YAML that loads `DMFXPlugin`:

```yaml
GlobalPlugins:
  - Type: LinkerPlugin
    Name: DMFXPlugin
    Library: DMFXPlugin
```

Save it as `/path/to/DMFX/test/Plugin/Inputs/dmfx.config` or your own
path.

## 3. Generate a binary map `.map.bin` File

Use a small C source file without external library dependencies for the first
link. The repository includes `test/Plugin/Inputs/dmfx_input.c` for this purpose:

```console
export PLUGIN_DIR="${BUILD}/dmfx_plugin"
export DMFX_CONFIG=/path/to/DMFX/test/Plugin/Inputs/dmfx.config

env LD_LIBRARY_PATH="${TOOLCHAIN}/lib" \
  hexagon-clang -c /path/to/DMFX/test/Plugin/Inputs/dmfx_input.c -o app.o
env LD_LIBRARY_PATH="${TOOLCHAIN}/lib" \
  ld.eld -m hexagonelf app.o -L"${PLUGIN_DIR}" \
  --plugin-config "${DMFX_CONFIG}" \
  --dmfx -Map app.map.txt -o app.elf
```

`-m hexagonelf` selects the linker emulation matching the Hexagon object;
do not rely on the linker's default target. The per-command `LD_LIBRARY_PATH`
selects the toolchain's bundled runtime libraries without changing the runtime
used by the DMFX application or Python.

Expected output files:

- `app.elf`
- `app.map.txt`
- `app.map.bin`

```{tip}
The plugin writes output based on `-o` name. For `-o app.elf`, the binary map is
`app.map.bin`.
```

## 4. Open in GUI

```console
dmfx --map-file app.map.bin
dmfx --map-file app.map.bin --elf app.elf
dmfx --elf app.elf
dmfx --text-map app.map.txt
```

Good first checks in the GUI:

- Summary view opens without errors.
- Output Sections table is populated.
- Symbols view opens from Output Sections row click.

### Launch on Windows

Before launching a Windows build, use `windeployqt` from the matching Qt 6
installation to gather and deploy the executable's Qt runtime dependencies:

```powershell
windeployqt 'C:\path\to\dmfx.exe'
```

### Export a Dashboard Without Opening the GUI

```console
dmfx --dashboard --map-file app.map.bin --elf app.elf
```

Open `dmfx_app.map.bin_dashboard/index.html` in a browser. The output directory
is created in the current working directory, and the command exits after
exporting all built-in dashboard pages. Keep the HTML pages, CSS, and JavaScript
together when sharing the directory. No display server or web server is needed.

See [Offline HTML Dashboard](dashboard.md) for other input formats, browser
interactions, output naming, and troubleshooting.

## 5. Validate with CLI

```console
dmfx-query --map-file app.map.bin --elf app.elf --summary-only
```

This should print section headings and record counts for map + ELF data.

## 6. Validate with Python

```console
export PYTHONPATH="${BUILD}/dmfx_plugin${PYTHONPATH:+:${PYTHONPATH}}"
/path/to/python-used-for-build - <<'PY'
import DMFXPy

m = DMFXPy.load_full_map_file("app.map.bin")
print("target:", m.header.target_triple)
print("output sections:", len(m.outputSections) - 1)
PY
```

For plugin-generated maps, `outputSections[0]` is a sentinel record, not an
output section, so the count excludes it.

## Typical Workflows

- Developer local analysis:
  - generate map + ELF from your current build
  - open `dmfx` and inspect Summary, Output Sections, and Symbols
- CI size regression check:
  - run `dmfx-query --summary-only`
  - diff output between builds
- Shareable build report:
  - run `dmfx --dashboard --map-file app.map.bin`
  - retain the generated dashboard directory as a report artifact
- Custom dashboards/scripts:
  - load records through `DMFXPy`
  - export CSV/JSON from your own scripts

## Troubleshooting

- `plugin-config ... not found`:
  verify YAML path and permissions.
- `does not export DMFX app factory`:
  this is for GUI app plugins, not linker plugin YAML; check you are loading the
  correct plugin type for your command.
- `dmfx-query` exits with usage error:
  verify mutually-exclusive inputs (`--map-file`, `--text-map`, `--gnu-map`,
  `--archive`).
- no `.map.bin` generated:
  ensure both `--dmfx` and `-Map` are present in linker invocation.
- CMake reports that Clang cannot compile a test program or cannot find
  `-lstdc++`:
  install the host C++ standard library development files and ensure Clang
  selects the matching GCC installation. If necessary, pass
  `-DCMAKE_CXX_FLAGS=--gcc-install-dir=/path/to/gcc-installation` when configuring.
- `DMFXPlugin` compilation reports missing ELD API members such as
  `getMemoryRegions`, `getVMAMemoryRegion`, or `getLMAMemoryRegion`:
  select an ELD toolchain that supports this DMFX revision with `TOOLCHAIN_PATH`,
  and rebuild against its matching headers and runtime libraries.

## Next Pages

- [Building and Testing](testing.md)
- [Views and Features](views-and-features.md)
- [Offline HTML Dashboard](dashboard.md)
- [DMFX Plugin](dmfx-plugin.md)
- [dmfx-query](dmfx-query.md)
- [Python Tools](python-tools.md)
