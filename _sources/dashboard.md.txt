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
| Rules | `rules.html` | Linker rules with matched-section counts and expandable matched-input-section and symbol drilldowns |
| Input Sections | `input-sections.html` | Input-section sizes, addresses, types, flags, and origin object/archive information |
| Symbols | `symbols.html` | Symbol sizes, values, types, bindings, and section/file/archive associations |
| Segments | `segments.html` | Segment types, permissions, addresses, offsets, sizes, alignment, and output sections |
| Input Analysis | `input-analysis.html` | Expandable input-file hierarchy with byte-size column, archive/object input tables, section-summary values, and section/symbol detail tables |
| Search | `search.html` | Output sections, input sections, symbols, and segments in one searchable page |
| Linker Scripts | `linker-scripts.html` | Expandable script paths and embedded script contents, when available |
| Memory Reports | `memory-reports.html` | Memory-region attributes, capacity, used/free space, section-type breakdowns, and mapped output sections |

Tables preserve the GUI's prepared column labels, displayed values, tooltips,
and default row order, except for dashboard-specific additions and ordering.
Memory Reports orders each region's output sections by size, largest first.
Input Analysis exports all its table tabs, including
tables populated lazily in the GUI. Views without records remain accessible
with empty tables or an unavailable-records message. Relocatable ELF objects
and relocatable archive members have Input Sections rather than Output
Sections, just as in the GUI.

## Discarded Records

For map records, Input Sections, Symbols, Input Analysis, rule drilldowns, and
search results exclude garbage-collected and discarded input sections and their symbols.
Common symbols explicitly marked garbage-collected are also excluded. The same
shared data filtering is used by DMFX; rule match counts reflect retained
sections, while raw map records remain available through the query tool.

The Symbols table first uses retained named map symbols. If no rows remain,
it falls back to available ELF symbols, including when all named map symbols
were excluded as garbage-collected or discarded. ELF symbols are displayed
normally, without applying map-record discard flags to ELF symbol indexes;
the linked ELF already reflects the linker's retention decisions. ELF rows
are not merged into a nonempty map-symbol table. This matches DMFX's Symbols
view and does not change filtering in Input Analysis or rule drilldowns.

## Summary Chart

Use the checkbox beside each section type to show or hide its pie slice.
Debug is unchecked by default; other section types are checked. Slice
proportions and tooltip percentages reflect the selected types. The size
table and overall total always include all types, regardless of selection.

## Memory Reports

Input Analysis's inputs tree, Archive Inputs and Object File Inputs tables include
one column per recorded memory region. Cells display the input's allocated bytes and its
percentage of the region's total capacity, for example `1.50KB | 2.34%`. Units use
1024-byte scaling; hover for exact bytes. A zero-capacity region displays `0.00%`.
Contributions sum non-discarded allocated input sections using the same runtime
and load mappings as Memory Reports. Identical VMA/LMA images count once; distinct
images count in their respective regions. Unmapped sections and linker padding
are not attributed to inputs. Region columns are absent when no regions are
recorded. Empty archive/object tables are hidden, including after filtering.
Tree region columns are labeled `<MemoryRegionName> Usage` and follow the Size
column. Directory and archive nodes sum
their descendant inputs' region contributions, with overflow-safe totals.
The columns remain readable without the interactive tree library.

`MemoryReportData` in `dm/Core/MemoryReportData.h` prepares the region and
output-section data independently of HTML rendering. Recorded VMA/LMA region
IDs take precedence. Missing IDs are inferred only when the entire section
fits exactly one region; invalid explicit IDs remain unmapped.

Each region's output-section table labels its counted-byte column
`<MemoryRegionName> Size (Bytes)`; these values contribute to that region's
used total, while non-allocated sections show zero in this column.

Usage sums allocated section sizes. BSS and NOLOAD sections occupy runtime
memory but do not have load images. Identical VMA/LMA mappings count once;
separate load images also consume their load region. Non-allocated sections
remain listed when explicitly mapped but do not affect used/free totals.
Free space is capacity minus used sizes, with overflow reported separately.
Alignment gaps outside sections and overlays are not
deduplicated or included as separate allocations. These are section-size
totals, not a linker-script location-counter/high-water report.

Maps that record region IDs but omit final section addresses still report
size-based usage, with a warning that address-layout validation is unavailable.
Sections with unresolvable mappings are listed separately. Maps without named
memory regions show an empty report rather than inventing regions.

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
- Expand or collapse Input Analysis folders with their arrows or the keyboard's
  Left/Right keys. **Expand all** and **Collapse all** control the full hierarchy.
  The right-aligned **Size (Bytes)** column uses exact input-file byte sizes;
  folders aggregate the input-file records beneath their paths, including
  records sharing a path. These are input-file sizes, not linked section sizes.
  Filtering matches tree names and byte sizes, opens matching ancestors, and
  restores the previous expansion state when cleared.
- Input Analysis shows horizontal tree-row gridlines and a vertical size-column
  divider. Click an input name (or activate it with the keyboard) to jump to
  **Input Details** below and show matching archive/object, input-section,
  output-section, and symbol rows. Folder clicks include the inputs beneath
  that path. Text filtering combines with this selection; **Show all inputs**
  clears the selection without clearing the text filter.
- Use the Search page to filter across its four record tables. A URL query
  such as `search.html?q=function_one` initializes the filter.
- On narrow screens, navigation moves above the content instead of remaining
  fixed on the left.

The dashboard is a static snapshot. It does not reproduce GUI-only features
such as ScratchPad, plugin windows, or chart drilldown. Input selection filters
the exported tables rather than reloading source data. Tables remain usable
independently of the original input files.

All records are materialized during export and loaded into the browser; tables
are not paginated or virtualized. Very large maps and extensive rule drilldowns
can therefore require substantial memory and produce large reports.

## Sharing and Regeneration

Dashboard generation prepares immutable display snapshots without constructing
GUI windows. Existing table data presenters and shared rule relationship indexes
preserve GUI values and default ordering. Normalized input paths and padding
totals are prepared once per export; Search reuses source-page table snapshots.

Independent HTML pages render with at most four workers. Set
`DMFX_DASHBOARD_THREADS=1` for serial generation, or choose two to four workers.
Larger values are capped at four; invalid or nonpositive values use the default.
Workers do not access widgets, mutable map caches, or output files. Rendering
buffers are bounded, and files are staged on the calling thread before any
commits, with the homepage committed last. Temporary-file creation failures do
not fall back to truncating an existing dashboard. Publication is atomic per
file, not a transaction covering the entire directory.

The generated directory contains HTML pages plus `dashboard.css` and
`dashboard.js`. Keep these files together when copying or sharing a report.
Chart.js, jQuery, and jsTree load from version-pinned jsDelivr CDN URLs with
Subresource Integrity checks. Charts and interactive input trees require access
to that CDN, or previously cached library responses. No web server or package
installation is required. Tables, their gridlines, filtering, and sorting use
local assets and remain available without network access. CDN scripts execute
in the report's page context; only view reports where this external dependency
is acceptable.
Use a browser with JavaScript and `BigInt` support for filtering and sorting.

The Summary pie chart uses Chart.js, with hover tooltips showing exact byte
totals and percentages. Ignore is included in the pie, the adjacent table,
and the summary total and percentages. The dashboard and DMFX
Summary pies use Code `#75FA61`, Data `#3282F6`, BSS `#EE8AF8`, Read Only
`#FFFD55`, No Alloc `#FF6E81`, and Debug `#808080`.
Zero-sized or empty summaries display a message instead
of a chart. The adjacent table remains available without JavaScript or if the
chart library cannot load. Filtering the table does not change the chart totals.
Without JavaScript or access to jsTree's CDN, Input Analysis retains its readable hierarchy and
size column. Empty inputs show a message without interactive tree controls.

Re-running the command for the same input filename replaces generated files in
the same directory. Inputs with the same basename share an output directory
when exported from the same working directory; use separate report parent
directories if you need to retain both dashboards.
Re-exporting also removes obsolete local library bundles and their old license
file from earlier dashboard versions. Unrelated files are not removed.

Reports can include symbol names, full file paths, linker command lines, and
linker-script contents. Review the exported data before sharing it.

## Implementation and Maintenance

`dmfx_app/tools/HTMLDashboard.cpp` renders escaped HTML from the GUI's prepared
tables and trees. Browser behavior and styling live separately in
`dmfx_app/include/dm/Resources/HTMLDashboard/dashboard.js` and `dashboard.css`.
The application script and stylesheet are embedded through Qt resources, so
installed exports do not depend on the source tree. Rebuild DMFX after changing
either asset or the HTML generator.

Summary loads Chart.js 4.6.1; Input Analysis loads jQuery 3.7.1 followed by jsTree
3.3.17. Other pages load no third-party scripts. When updating a library version,
verify the CDN response against the official npm distribution, update the
SHA-384 integrity attribute and test expectations, and run the HTMLDashboard
tests. No local copies of these libraries are embedded or exported.

A small jsTree plugin renders the size column using text-only
DOM nodes, preserving literal filenames and exact byte strings. The dashboard's
CSS supplies the tree theme without sprite images or external stylesheets.

Filtering caches row search text and disclosure descendants; sorting computes
cell keys once per click, reuses an `Intl.Collator`, and batches row moves in a
document fragment. Table operations use native DOM APIs; jQuery is limited to
the jsTree integration.

The `test/App/HTMLDashboard` lit tests cover input formats, data parity,
escaping, failed exports, output-path safety, and browser interactions. Browser
checks require a Chromium-compatible executable detected by the lit configuration.
Browser checks also require network access to the CDN.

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
- **Missing styling, interactions, or chart:** keep `dashboard.css`
  and `dashboard.js` next to the HTML pages and enable JavaScript in the browser.
  If only the chart or interactive tree is missing, check access to
  `cdn.jsdelivr.net`, browser security policies, and script integrity errors.
- **An empty view:** check whether the input provides those records. Text maps
  can lack complete segment information, and input-only relocatable data has
  no Output Sections.
