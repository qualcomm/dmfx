# DMFX Documentation

<div class="dmfx-hero">
  <p class="dmfx-pill">DMFX App + CLI + Python</p>
  <h2>Analyze builds with one shared data model.</h2>
  <p>
    DMFX File Explorer includes a GUI application, linker plugin, command-line tools,
    and Python APIs for exploring map/ELF layout data from build outputs.
  </p>
</div>

## Start Here

If you are new to the project, read [Getting Started](getting-started.md) first.
It gives a practical end-to-end workflow:

1. Build the tools.
2. Generate a binary map `.map.bin` file.
3. Inspect with GUI, an offline dashboard, CLI, and Python APIs.

Documentation build target: `dmfx-docs`.

```console
cmake -S /path/to/DMFX -B /path/to/build -G Ninja -DDMFX_APP_ENABLE_SPHINX_DOCS=ON
ninja -C /path/to/build dmfx-docs
```

## Pick a Workflow

<div class="dmfx-grid">
  <div class="dmfx-card">
    <h3>Use the GUI</h3>
    <p>Read <a href="views-and-features.html">Views and Features</a> and <a href="output-section-view.html">Output Section View</a> for navigation and drilldown behavior.</p>
  </div>
  <div class="dmfx-card">
    <h3>Share an Offline Dashboard</h3>
    <p>Use <a href="dashboard.html">Offline HTML Dashboard</a> to export the built-in views with <code>dmfx --dashboard</code> and inspect them in a browser.</p>
  </div>
  <div class="dmfx-card">
    <h3>Generate Map Data</h3>
    <p>Read <a href="dmfx-plugin.html">DMFX Plugin</a> to configure linker plugin output and validate generated map files.</p>
  </div>
  <div class="dmfx-card">
    <h3>Automate in CI</h3>
    <p>Use <a href="dmfx-query.html">dmfx-query</a> for deterministic reports and <a href="text2binarymap.html">text2binarymap</a> for map conversion pipelines.</p>
  </div>
  <div class="dmfx-card">
    <h3>Script with Python/C++</h3>
    <p>Use <a href="python-tools.html">DMFXPy/dmfx.py</a> and <a href="mapdata-cxx-api.html">MapData C++ API</a> for integrations and custom analysis.</p>
  </div>
</div>

## Documentation Map

| Page | What it covers | Best for |
| --- | --- | --- |
| [Getting Started](getting-started.md) | End-to-end setup and first successful run | New users |
| [Building and Testing](testing.md) | GoogleTest dependencies, offline builds, lit, and coverage | Contributors and CI owners |
| [Views and Features](views-and-features.md) | Window-level behavior and launch modes | GUI users |
| [Offline HTML Dashboard](dashboard.md) | HTML export, output naming, navigation, and browser interactions | Report authors and CI users |
| [App Plugins](app-plugins.md) | Runtime GUI plugin API and lifecycle | Extenders |
| [Data Inputs](data-inputs.md) | Map, ELF, archive, and mixed-input behavior | Anyone debugging load behavior |
| [DMFX Plugin](dmfx-plugin.md) | `eld` plugin setup and map generation | Toolchain/build owners |
| [Output Section View](output-section-view.md) | Detailed table columns and interactions | GUI users |
| [text2binarymap](text2binarymap.md) | Text-map conversion flow | Build/CI owners |
| [dmfx-query](dmfx-query.md) | CLI querying and output semantics | Automation/reporting owners |
| [Python Tools](python-tools.md) | `DMFXPy` and `dmfx.py` usage | Python users |
| [MapData C++ API](mapdata-cxx-api.md) | Core C++ API surface | C++ integrators |

```{toctree}
:maxdepth: 2
:caption: Contents

getting-started
testing
views-and-features
dashboard
app-plugins
data-inputs
dmfx-plugin
output-section-view
text2binarymap
dmfx-query
python-tools
mapdata-cxx-api
```

## Indices

- {ref}`genindex`
- {ref}`search`
