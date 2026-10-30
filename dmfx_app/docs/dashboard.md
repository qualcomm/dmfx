# Offline HTML Dashboard

Use `dmfx --dashboard` to export the built-in DMFX views as local HTML pages.
The command loads the same data used by the GUI, writes the dashboard, and exits
without opening a window. A display server is not required, but the DMFX and Qt
runtime dependencies must still be installed.

## Generate a Dashboard

Provide an explicit input option:

```console
dmfx --dashboard --map-file build/app.map.bin
dmfx --dashboard --text-map build/app.map
dmfx --dashboard --gnu-map build/app.gnu.map
dmfx --dashboard --elf build/app.elf
dmfx --dashboard --archive build/libapp.a
```

To enrich a binary map with its corresponding ELF metadata:

```console
dmfx --dashboard --map-file build/app.map.bin --elf build/app.elf
```

The map input remains the source of linker-specific relationships. See
[Data Inputs](data-inputs.md) for loading, conversion, and ELF enrichment rules.

`--map-file`, `--text-map`, `--gnu-map`, and `--archive` are mutually exclusive.
`--dashboard` is an export flag, not a GUI view selector: combining it with
`--summary` or `--input-analysis` still exports all dashboard pages and uses
Summary as the homepage. Diff modes, app plugin options, and
`--dump-input-analysis-tree` are not supported with `--dashboard`.

The flag is named `--dashboard`; the former `--emit-html` name is not accepted.

## Output Directory

The dashboard is written to `dmfx_<input filename>_dashboard` in the **current
working directory**, not necessarily alongside the input. The filename retains
all extensions:

| Input | Dashboard homepage, relative to the current directory |
| --- | --- |
| `build/app.map.bin` | `dmfx_app.map.bin_dashboard/index.html` |
| `build/app.map` with `--text-map` | `dmfx_app.map_dashboard/index.html` |
| `build/app.gnu.map` with `--gnu-map` | `dmfx_app.gnu.map_dashboard/index.html` |
| `build/app.elf` | `dmfx_app.elf_dashboard/index.html` |
| `build/libapp.a` | `dmfx_libapp.a_dashboard/index.html` |

With a map and ELF together, the dashboard directory uses the map filename.
Text-map conversion writes a sibling binary map, such as `app.map.bin`, before
exporting; the dashboard directory still uses the original text-map filename.

To place the dashboard in a specific parent directory, change directories
before running DMFX and use an absolute input path:

```console
mkdir -p reports
cd reports
dmfx --dashboard --map-file /path/to/build/app.map.bin
```

On success, the command prints the path to `index.html` and exits with status
`0`. An input, conversion, directory-creation, or file-write failure returns
status `1` and reports a diagnostic.

Assets and pages are staged in temporary files before any generated file is
replaced. A staging failure leaves existing generated files unchanged. Each
replacement is atomic, and `index.html` is committed last so a new homepage
is not published before its dependencies. The directory as a whole is not an
atomic transaction: a commit failure or interrupted export can still leave
mixed versions of files. Rerun a failed export before sharing its output.
Symbolic links are not accepted as the dashboard directory or generated files.

## Pages and Navigation

Open the generated `index.html` directly in a browser. The left-hand navigation
links to every exported view:

| View | Page | Contents |
| --- | --- | --- |
| Summary | `index.html` | Section-type byte totals, percentage breakdown, pie chart, and map-header information |
| Output Sections | `output-sections.html` | Output-section sizes, padding, types, offsets, addresses, alignment, flags, and segment associations |
| Rules | `rules.html` | Linker rules with expandable matched-input-section and symbol drilldowns |
| Input Sections | `input-sections.html` | Input-section sizes, addresses, types, flags, and origin object/archive information |
| Symbols | `symbols.html` | Symbol sizes, values, types, bindings, and section/file/archive associations |
| Segments | `segments.html` | Segment types, permissions, addresses, offsets, sizes, alignment, and output sections |
| Input Analysis | `input-analysis.html` | Input-file hierarchy, archive/object input tables, section-summary values, and section/symbol detail tables |
| Search | `search.html` | Output sections, input sections, symbols, and segments in one searchable page |
| Linker Scripts | `linker-scripts.html` | Expandable script paths and embedded script contents, when available |

Tables preserve the GUI's prepared column labels, displayed values, tooltips,
and default row order. Input Analysis exports all its table tabs, including
tables populated lazily in the GUI. Views without records remain accessible
with empty tables or an unavailable-records message. Relocatable ELF objects
and relocatable archive members have Input Sections rather than Output
Sections, just as in the GUI.

## Browser Interactions

- Use **Filter rows in this view** for case-insensitive substring filtering.
  Clear the field to restore all rows. This is not the GUI's wildcard or regex
  search mode. Matching drilldowns expand automatically; clearing the filter
  restores their previous expanded or collapsed state.
- Click a table's column-heading button to alternate ascending and descending
  sorting. Numeric sorting handles hexadecimal addresses and 64-bit integers;
  size columns use exact byte-value tooltips where available, so rounded KB/MB
  labels do not change the underlying size order.
- Expand Rules entries to inspect matched input sections, then expand a
  matched section to inspect its symbols.
- Expand Linker Scripts entries to read embedded contents. Filtering this
  page also matches script text.
- Use the Search page to filter across its four record tables. A URL query
  such as `search.html?q=function_one` initializes the filter.
- On narrow screens, navigation moves above the content instead of remaining
  fixed on the left.

The dashboard is a static snapshot. It does not reproduce GUI-only features
such as ScratchPad, plugin windows, dynamic input-tree selection, or chart
drilldown. Tables remain usable independently of the original input files.

All records are materialized during export and loaded into the browser; tables
are not paginated or virtualized. Very large maps and extensive rule drilldowns
can therefore require substantial memory and produce large reports.

## Sharing and Regeneration

The generated directory contains HTML pages plus `dashboard.css` and
`dashboard.js`. Keep these files together when copying or sharing a report.
No web server, network connection, or external JavaScript libraries are needed.
Use a browser with JavaScript and `BigInt` support for filtering and sorting.

Re-running the command for the same input filename replaces generated files in
the same directory. Inputs with the same basename share an output directory
when exported from the same working directory; use separate report parent
directories if you need to retain both dashboards.

Reports can include symbol names, full file paths, linker command lines, and
linker-script contents. Review the exported data before sharing it.

## Implementation and Maintenance

`dmfx_app/tools/HTMLDashboard.cpp` renders escaped HTML from the GUI's prepared
tables and trees. Browser behavior and styling live separately in
`dmfx_app/include/dm/Resources/HTMLDashboard/dashboard.js` and `dashboard.css`.
Both assets are embedded through Qt resources, so installed exports do not
depend on the source tree. Rebuild DMFX after changing either asset.

The `test/App/HTMLDashboard` lit tests cover input formats, data parity,
escaping, failed exports, output-path safety, and browser interactions. Browser
checks require a Chromium-compatible executable detected by the lit configuration.

## Troubleshooting

- **Unknown option:** use `--dashboard`, not `--emit-html`, and make sure the
  executable has been rebuilt with dashboard support.
- **Missing or invalid input:** check the explicit input path and the diagnostic
  identifying the affected option.
- **Cannot create the dashboard directory:** check the current working
  directory's permissions and whether the destination name is already a file.
- **Cannot write an asset or page:** check permissions and conflicting files
  or directories in the destination. Resolve the diagnostic and rerun the
  export before sharing a partially generated report.
- **Missing styling or interactions:** keep `dashboard.css` and `dashboard.js`
  next to the HTML pages and enable JavaScript in the browser.
- **An empty view:** check whether the input provides those records. Text maps
  can lack complete segment information, and input-only relocatable data has
  no Output Sections.
