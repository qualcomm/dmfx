# Output Section View

The Output Sections view is the main section-level table in DMFX App. It is
created by `OutputSectionWindow` and backed by `OutputSectionTableView` and
`OutputSectionTableData`.

## Displayed Data

The standard view shows one row per non-empty output section. Zero-sized
sections are skipped. Sections excluded by the remove workflow are hidden, and
a summary row reports how many were removed.

Columns:

- `Output Section`: section name from the map string table.
- `Size (<unit>)`: output-section size. In Input Analysis backflow mode this
  shows selected-input contribution.
- `Padding (<unit>)`: total padding tied to the output section.
- `ELF Type`: section type (`PROGBITS`, `NOBITS`, and so on).
- `Offset`: file offset.
- `VMA`: virtual memory address.
- `LMA`: load/physical memory address.
- `Alignment`: section alignment.
- `Entry Size (<unit>)`: ELF entry size.
- `Flags`: decoded ELF section flags (`W`, `A`, `X`, ...).
- `Segments`: comma-separated linker segment names that contain the output
  section. The value is blank when the map has no segment association or the
  associated segment has no name.

## Filtering and Sorting

- `Filter Sections` applies case-sensitive wildcard matching on section names.
- rows not matching are hidden until reset.
- numeric columns sort by numeric value, not formatted display strings.
- size columns share the largest binary unit supported by the smallest non-zero
  displayed size; hovering a size shows the exact value in bytes.

## Toolbar and Navigation

The view integrates toolbar actions for both table workflow and cross-view
navigation.

Table workflow actions:

- `Remove Item` and `Update View`: enable row checkboxes, exclude checked
  output sections, then refresh.
- `Clear Excluded IDs`: clear exclusion state and restore all rows.
- `Open Linker Scripts`: show/hide script-file hierarchy.
- `Show Paddings`: show/hide padding table.
- `Clear Selection`: clear output-section selection state.
- Column close controls: hover a column header and click its `X` control to
  hide that column. The `Columns` menu appears when one or more columns are
  hidden; select a column in that menu to restore it. Hidden-column choices
  apply only to the current view session.

Cross-view actions:

- `Home`: open Summary.
- `Symbols`: open Symbols.
- `Input Analysis`: open Input Analysis.
- `ScratchPad`: open the shared markdown notes dock.

Standard actions:

- `Help`. Quit is available from the Summary toolbar.

## Selection and Drilldown

Row click behavior:

- opens Symbols and filters symbol rows to the selected output section;
- emits selected output-section IDs for linked views.

When the padding table is visible:

- current selection filters padding rows to matching output-section IDs;
- no selection shows all padding records.

Other views can filter Output Sections directly:

- Summary pie-slice selection filters by section type.
- Segments view selection filters by segment membership.

## Linker Script Hierarchy and Reset

The linker-script hierarchy tree can highlight associated output sections.
`Reset` clears all of the following:

- name filter;
- row highlight state;
- hierarchy selection;
- table selection.
