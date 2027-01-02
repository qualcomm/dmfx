# DMFX App Views and Features

DMFX App loads DMFX binary map files, ELF files, or both, and presents the
records through focused Qt views. The GUI entry point is the `dmfx`
executable built from `dmfx_app/tools/main.cpp`.

## In-App Help

Click the Help icon or press F1 in Summary, Output Sections, Input Sections,
Symbols, Input Analysis, Rules, Segments, Linker Scripts, Search, Diff, or
ELF Diff to open guidance for that view. Each help page explains the data,
available interactions, and accounting or input-data limitations. The read-only
dialog supports scrolling and copying; close it with Close or Escape.
Scratchpad also has a Help button explaining shared notes and Save Markdown.

Search guidance distinguishes case-insensitive substring matching from
case-sensitive wildcard patterns (`*` and `?`), rather than regular expressions.
Summary guidance covers category checkboxes, the selected-category Total,
Debug being hidden initially, and section-type drilldown for both linked and
input-only relocatable data.

## Launch Modes and Inputs

Single-input mode (default Summary view):

```console
dmfx --map-file build/app.map.bin
dmfx --text-map build/app.map
dmfx --archive build/libapp.a
```

Open Summary from an ELD text map or GNU ld.bfd map (auto-converted to
`.map.bin` before loading):

```console
dmfx --text-map build/app.map
dmfx --gnu-map build/app.gnu.map
```

Open Summary from a static archive (`.a`) with map records synthesized from
archive members:

```console
dmfx --archive build/libapp.a
```

Open the default view with an ELF file and any sibling `.bin` map that the
loader can find:

```console
dmfx --elf build/app.elf
dmfx --map-file build/app.map.bin --elf build/app.elf
```

Relocatable ELF inputs (`ET_REL` object files) are represented as Input
Sections. Every object-file section is listed there, while Output Sections is
empty. Summary pie-slice drilldown opens a filtered Input Sections view rather
than Output Sections. The same rule is applied independently to each archive
member: relocatable members provide Input Sections only, whereas executable and
shared-object members provide Output Sections.

Direct view launch:

```console
dmfx --map-file build/app.map.bin --input-analysis
dmfx --summary --map-file build/app.map.bin
```

Map diff mode:

```console
dmfx --diff \
  --map-file-old build/old/app.map.bin \
  --map-file-new build/new/app.map.bin \
  --elf-old build/old/app.elf \
  --elf-new build/new/app.elf
```

ELF diff mode:

```console
dmfx --elf-diff --elf-old build/old/app.elf --elf-new build/new/app.elf
```

Validation rules implemented by the launcher:

- Positional inputs are rejected; use explicit options.
- Only one view flag is allowed: `--summary`, `--input-analysis`, `--diff`,
  `--elf-diff`, or `--plugin-view`.
- `--map-file`, `--text-map`, `--gnu-map`, and `--archive` are mutually exclusive.
- `--diff` requires both `--map-file-old` and `--map-file-new`.
- `--elf-diff` requires both `--elf-old` and `--elf-new`, and rejects
  map-old/map-new inputs.
- `--plugin-path` is accepted only with `--summary` or `--plugin-view`.
- `--plugin-view` requires `--plugin-path`.
- `--plugin-inputs-dir` requires `--plugin-path`.

For automation, `--dump-input-analysis-tree` with `--input-analysis` prints the
Input Analysis tree and exits.

## Offline HTML Dashboard

Use `--dashboard` with a single input to export the built-in views and exit
without opening the GUI or requiring a display server:

```console
dmfx --dashboard --map-file build/app.map.bin
```

The exporter creates `dmfx_<input filename>_dashboard` in the current working
directory, retaining the input filename's extensions. For example, `app.map.bin`
produces `dmfx_app.map.bin_dashboard/index.html`. Text-map conversion retains
the original text-map filename for the dashboard directory.

Open `index.html` in a browser. The left navigation includes Summary (the
homepage), Output Sections, Rules, Input Sections, Symbols, Segments,
Input Analysis, Search, and Linker Scripts. Tables preserve GUI data and support
filtering, sorting, and expandable rule drilldowns. All assets are local; keep
the generated directory together when sharing it.

See [Offline HTML Dashboard](dashboard.md) for the full input/output examples,
page contents, browser interactions, regeneration behavior, supported options,
and troubleshooting.

## Summary View

Summary is the default view when no specific view flag is passed.

Primary content:

- a size-summary pie chart over section-type totals (`Code`, `Data`,
  `Read Only`, `BSS`, `Debug`, `No Alloc`);
- a map-info table with key map-header fields.

Toolbar actions:

- when the loaded data has Output Sections: `Output Sections`, `Rules`,
  `Input Sections`, `Symbols`, `Input Analysis`, and `Segments` open those
  windows directly. This includes archives containing executable or
  shared-object members.
- when the loaded data has no Output Sections, such as a relocatable `--elf`
  input or an archive containing only relocatable members: `Output Sections`
  and `Rules` are hidden; `Input Sections`, `Symbols`, `Input Analysis`, and
  `Segments` remain available.
- `ScratchPad` opens the shared notes dock.
- plugin actions are added when `--plugin-path` loads app plugins.
- built-in search controls:
  - `SummarySearchInput`
  - `SummaryRegexCheckbox`
  - `SummarySearchButton`

Search behavior:

- empty search text is ignored;
- substring search is case-insensitive;
- checked Wildcard search uses case-sensitive wildcard patterns.

Pie-chart drilldown:

- when Output Sections are available, clicking a section-type slice opens
  Output Sections and filters rows to that section type;
- for input-only relocatable data, clicking a section-type slice opens Input
  Sections and applies the same section-type filter.

## Output Sections View

Output Sections is the main section-level table (`OutputSectionWindow`).

- one row per non-empty output section;
- `Segments` lists the linker segments containing each output section;
- numeric sorting for size/address columns;
- case-sensitive wildcard filter (`Filter Sections`);
- optional padding table and linker-script hierarchy tree;
- closable column headers: click a header's `X` control to hide it, then use
  the `Columns` toolbar menu to restore hidden columns for the current view
  session.

Cross-view navigation:

- row click opens Symbols filtered to the selected output section;
- toolbar provides `Home`, `Symbols`, `Input Analysis`, and `ScratchPad`
  navigation;
- toolbar also includes `Input Sections` navigation.
- segment drilldown and summary-slice drilldown apply table filters here.

See [Output Section View](output-section-view.md) for full table details.

## Linker Script Rules View

Rules (`RulesWindow`) shows linker-script placement rules and lets a user drill
from a rule down to the input sections and symbols it placed. The Summary
toolbar exposes it only when the loaded data has Output Sections; it is hidden
for input-only relocatable data.

Layout: three linked tables, left to right.

- **Rules** (`Output Section`, `Rule`): one row per rule, grouped by output
  section. Rows for rules whose output section has a name are listed first,
  grouped in output-section order; rules whose output section has no name
  (for example, an out-of-range or unresolved `output_section_id`) are
  listed afterward, with a blank `Output Section` cell. The `Rule` column
  shows the rule string with commas inserted before the `#Rule N` marker and
  before the trailing `[KIND]` suffix, for example
  `KEEP(*(.text)), #Rule 3, linker.cmd, [KEEP]`.
- **Matched Input Sections** (`Input Section`, `Input File`, `Size (<unit>)`):
  input sections placed by the selected rule.
- **Symbols** (`Symbol`, `Size (<unit>)`, `Value`, `Type`, `Binding`): resolved
  symbols belonging to the selected input section.

Selecting a row in one table filters the table to its right; selecting a
rule clears and repopulates the matched input sections, and selecting an
input section clears and repopulates its symbols.

Toolbar:

- `Filter Rules`: case-sensitive wildcard filter on the `Rule` column text;
  non-matching rows are hidden until the filter is cleared or reset.
- `ScratchPad` opens the shared notes dock.

## Symbols View

Symbols lists resolved symbols from map input or ELF symbols from ELF input.
For map input, symbols belonging to garbage-collected or discarded input
sections, and common symbols explicitly marked garbage-collected, are excluded.
If no named map symbol rows remain, the Symbols view falls back to available
ELF symbols. This includes maps whose named symbols were all excluded as
garbage-collected or discarded. ELF symbols are shown normally, without
applying map-record discard flags to ELF indexes, because the linked ELF
already reflects the linker's GC/discard decisions. ELF rows are not merged
into a nonempty map-symbol table. The HTML dashboard uses the same behavior;
Input Analysis and rule drilldowns continue to use filtered map records.

Columns:

- `Symbol`, `Size (<unit>)`, `Value`, `Type`, `Binding`, `Output Section`,
  `Input Section`, `Input File`, `Archive`.

Behavior:

- sorted by `Size` descending by default;
- row-based selection;
- supports filtering from Output Sections drilldown;
- supports filtering from Input Sections drilldown, and the Symbols window title
  includes the selected input section name.

Toolbar navigation:

- all launch modes: `Home`, `Output Sections`, `Input Sections`,
  `Input Analysis`, `ScratchPad`.

## Input Sections View

Input Sections (`InputSectionWindow`) is available from all main toolbars.
Garbage-collected and discarded input sections are excluded from this view,
Input Analysis, and rule drilldowns in both DMFX and the HTML dashboard. Rule
match counts include only retained sections. Raw map records and their IDs remain
unchanged for inspection through the data API and query tool.
For archive input, it lists archive-derived input sections with origin mapping
columns. Relocatable ELF files and relocatable archive members list all their
sections here and have no Output Section association.

Columns:

- `Input Section`, `Size (<unit>)`, `VMA`, `LMA`, `Type`, `Flags`, `Output Section`,
  `Origin Input Object File`, `Origin Archive File`.

Behavior:

- sorted by `Size` descending by default;
- row click opens Symbols filtered to the selected input section;
- Symbols title is updated with the selected input section name.

Toolbar navigation:

- all launch modes: `Home`, `Output Sections`, `Symbols`, `Input Analysis`,
  `ScratchPad`.

## Segments View

Segments lists segment records and supports drilldown into Output Sections.

Columns:

- `Segment`, `Type`, `Permissions`, `VMA`, `LMA`, `Offset`,
  `File Size (<unit>)`, `Memory Size (<unit>)`, `Alignment`, `Output Sections`.

Behavior:

- sorted by `Memory Size` descending by default;
- selecting/clicking a segment can open Output Sections filtered to the
  segment's member output sections.
- toolbar provides `ScratchPad`.

Segment names come from the ELD linker plugin's segment metadata. A blank
`Segment` value is valid when the linker did not assign a name to that ELF
program header; DMFX keeps the name blank rather than deriving one from the
segment type. The `Type`, `Permissions`, VMA/LMA, offset, and size columns
remain available for those records.

## Input Analysis View

Input Analysis opens with `--input-analysis` and requires input-table,
input-section, or resolved-symbol records.

Structure:

- input tabs (`All Inputs`, `Archive Inputs`, `Object File Inputs`);
- section summary pie chart;
- detail tabs (`Input Sections`, `Output Sections`, `Symbols`).

For input-only relocatable data, the `Output Sections` detail tab is empty;
section data is available from `Input Sections` instead.

Filter and refresh:

- `Filter Input Analysis` is case-insensitive;
- `Reset` clears the current filter;
- `Update View` recomputes detail tables for selected inputs.

Toolbar navigation:

- all launch modes: `Home`, `Output Sections`, `Input Sections`, `Symbols`,
  `ScratchPad`.

## Search View

Search is launched from Summary toolbar search controls and opens `SearchWindow`.

Layout:

- four tables in a 2x2 grid:
  - Symbols
  - Input Sections
  - Output Sections
  - Segments

For input-only relocatable data, matching sections appear in `Input Sections`;
the `Output Sections` search table has no rows.

Pattern matching:

- substring mode: case-insensitive;
- regex mode: case-sensitive.
- toolbar provides `ScratchPad`.

## Diff View

Diff mode (`--diff`) compares two binary maps and optionally enriches each side
with its corresponding ELF.

Tabs:

- `Build Size Diff`
- `Segments Diff`
- `Output Section Diff`, initially sorted by Old Size largest first, with all
  added, removed, and modified symbols for the selected section. Click Old Size, New
  Size, or Delta headers to toggle numeric ascending/descending order. Delta
  sorts by signed byte changes, and section-symbol drilldowns follow the selected
  section after sorting.

Highlighting:

- green for additions/growth;
- red for removals/reductions;
- yellow for changed string fields;
- gray for unchanged values.
- toolbar provides `ScratchPad`.

## ELF Diff View

ELF diff mode (`--elf-diff`) compares ELF-only records and shows:

- output-section field deltas;
- program-header field deltas;
- symbol field deltas.

Each table uses `Name`, `Field`, `Old ELF`, and `New ELF` columns and
highlights changed values.
Type and Flags show decoded names without numeric values. Raw
values still determine changes; numeric-only values remain when no name is
available. Binding retains its existing display format.
- toolbar provides `ScratchPad`.

## Shared Behavior

If a view has no data, DMFX does not open it. The window you are in shows a
notification and a status bar message for a few seconds instead. For example,
text maps have no Rules or Segments records, and relocatable objects have no
Output Sections. Search is the exception: it opens even without matches.

- ScratchPad is a synchronized dock shared across all open views. Opening it in
  any view opens it everywhere, and closing it in one view closes it everywhere.
- notes are synchronized live across windows and can be saved as markdown
  (`.md`) via the dock's `Save Markdown` action.
- tables are read-only by default;
- size/address columns use numeric-aware items for correct sorting;
- windows use build-aware titles from `MapData::getBuildString(...)`;
- default GUI startup maximizes the active window.
