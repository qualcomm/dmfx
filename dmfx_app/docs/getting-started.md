# Getting Started

This page gives a practical first run for DMFX: build, generate data,
inspect results.

## What You Get

After this workflow you will have:

- a generated DMFX binary map (`.map.bin`);
- an ELF (`.elf` or equivalent);
- a GUI session (`dmfx`) with loaded data;
- an optional offline HTML dashboard (`dmfx --dashboard`);
- a CLI report (`dmfx-query`);
- a Python read path (`DMFXPy`).

## Prerequisites

- CMake 3.25 or newer, Ninja, and a C++17 compiler
- LLVM development headers/libraries, CMake package files, and `FileCheck`
- Qt 6 `Core`, `Widgets`, `Charts`, and `Core5Compat` development packages
- Bitsery headers
- A compatible toolchain to generate binary map:
  - `hexagon-clang`
  - `ld.eld`
- Python 3.11 or newer, matching development headers/libraries, and a compatible
  pybind11 installation for `DMFXPy`: 3.0.3 or newer, or a compatible 2.x
  release. Versions 3.0.0 through 3.0.2 leak Python binding objects and are
  rejected. Pass `-Dpybind11_DIR=<package>/share/cmake/pybind11` to select a
  package explicitly instead of discovering `pybind11-config` on `PATH`.
- GoogleTest for the C++ test binaries: an installed CMake package or source
  tree, or HTTPS access to GitHub for CMake's pinned 1.17.0 download. See
  [Building and Testing](testing.md) for online and offline setup.
- Sphinx + MyST (for documentation builds)

## 1. Configure and Build

```console
cmake -S /path/to/DMFX -B /path/to/build -G Ninja \
  -DTOOLCHAIN_PATH=/path/to/toolchain \
  -DDMFX_APP_ENABLE_SPHINX_DOCS=ON

ninja -C /path/to/build dmfx DMFXPlugin dmfx-query text2binarymap
```

CMake selects an available Python 3.11+ interpreter with matching development
files. To choose one explicitly, add
`-DPython3_EXECUTABLE=/path/to/python3.12` to the configure command. Run
`DMFXPy` and `dmfx.py` with the same Python major/minor version used for the
build; rebuild `DMFXPy` when changing versions.

If you only need docs output:

```console
ninja -C /path/to/build dmfx-docs
```

For a documentation-only build, no GoogleTest, Qt, LLVM, ELD, Bitsery, or compiled
`DMFXPy` installation is needed. Install Python 3.11+ and Ninja, then use an
isolated Python environment and the standalone documentation CMake project:

```console
python3 -m venv /path/to/docs-venv
. /path/to/docs-venv/bin/activate
python -m pip install -r dmfx_app/docs/requirements.txt
cmake -S dmfx_app/docs -B /path/to/docs-build -G Ninja \
  '-DDMFX_DOCS_SPHINX_OPTIONS=-W;--keep-going'
ninja -C /path/to/docs-build dmfx-docs
```

Run these commands from the repository root. The HTML site is written to
`/path/to/docs-build/html`. The `docs-oss-ubuntu22.yml` and
`docs-oss-ubuntu24.yml` GitHub workflows follow this standalone path on Ubuntu
22.04 and 24.04, respectively, with Python 3.12. Both upload the HTML site and
diagnostic logs as artifacts; neither deploys the site.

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

```console
export BUILD=/path/to/build
export PLUGIN_DIR=${BUILD}/dmfx_plugin
export DMFX_CONFIG=/path/to/DMFX/test/Plugin/Inputs/dmfx.config

hexagon-clang -c main.c -o app.o
ld.eld app.o -L${PLUGIN_DIR} \
  --plugin-config ${DMFX_CONFIG} \
  --dmfx -Map app.map.txt -o app.elf
```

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
export PYTHONPATH=/path/to/build/dmfx_plugin:${PYTHONPATH}
python3 - <<'PY'
import DMFXPy

m = DMFXPy.load_full_map_file("app.map.bin")
print("target:", m.header.target_triple)
print("output sections:", len(m.outputSections))
PY
```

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

## Next Pages

- [Building and Testing](testing.md)
- [Views and Features](views-and-features.md)
- [Offline HTML Dashboard](dashboard.md)
- [DMFX Plugin](dmfx-plugin.md)
- [dmfx-query](dmfx-query.md)
- [Python Tools](python-tools.md)
