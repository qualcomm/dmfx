# MapData C++ API

`DMFX::MapData` is the core C++ reader/model used by the GUI and CLI tools.
It provides lazy map deserialization, optional ELF enrichment, section
classification helpers, query APIs, and map-to-map diff helpers.

Primary header:

- `dmfx_app/include/dm/Core/MapData.h`

## Construction and Loading

```cpp
#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>

DMFX::MapConfig config;
config.setMapFileName("build/app.map.bin");
config.setELFFileName("build/app.elf"); // optional

DMFX::MapData data(&config);
if (data.readBinaryMap() != 0) {
  // handle load failure
}
```

Load behavior:

- map input can be binary map, ELF-only fallback path, or map+ELF;
- map records remain authoritative for linker relationships;
- ELF records enrich output sections and expose ELF symbols/program headers.

## Core Record Accessors

`MapData` aliases schema records and exposes read-only vectors:

- `getMapFile()`
- `getOutputSectionVector()`
- `getSegmentVector()`
- `getMemoryRegionVector()`
- `getOutputSectionPaddingVector()`
- `getInputTableVector()`
- `getInputSectionVector()`
- `getFragmentVector()`
- `getResolvedSymbolVector()`
- `getCommonSymbolVector()`

ID/name helpers:

- `getStringFromId(...)`
- `getOutputSectionFromID(...)`, `getOutputSectionNameFromID(...)`
- `getInputSectionFromID(...)`, `getInputSectionNameFromID(...)`
- `getSegmentFromID(...)`, `getSegmentNameFromID(...)`
- `getSymbolFromID(...)`, `getSymbolNameFromID(...)`
- `getCommonSymbolFromID(...)`

## Section-Type and Size APIs

Classification helpers:

- `getSectionType(...)`
- `getSectionTypeString(...)`
- `getOutputSectionSizeTotalsByType()`

These are used by Summary and Input Analysis aggregation logic.

Raw input-section and resolved-symbol accessors preserve every record and its
original ID, including discarded records. Presentation code uses
`isDiscardedInputSection(section)` (`discarded_kind != 0`) and
`isDiscardedSymbol(symbolID)` to exclude garbage-collected/discarded sections,
their symbols, and common symbols explicitly marked garbage-collected.
`getInputSectionIDsForRule()` and `getSymbolIDsForInputSection()` return only
retained record IDs, and Input Analysis additionally excludes debug records.

`isDiscardedSymbol(symbolID)` expects an original resolved-symbol record ID
from the map, not an ELF symbol index. `SymbolsTableData::prepareSymbolsData()`
first prepares retained named map-symbol rows. If those rows are empty, it
uses `getELFSymbolInfo()` as a fallback, even when named map symbols existed
but were all filtered out. ELF fallback rows are displayed normally rather
than checked against map-record discard flags; they are not merged into a
nonempty map-symbol table. DMFX and the HTML dashboard share this preparation.

## ELF Query APIs

ELF record access:

- `getELFOutputSectionInfo()`
- `getELFSymbolInfo()`
- `getELFProgramHeaderInfo()`

Symbol filters:

- `getELFSymbols(filter)`
- `getELFSymbolsForSectionIndex(...)`
- `getELFSymbolsForSectionName(...)`
- `getELFSymbolsForOutputSectionName(...)`
- `getELFSymbolsForBinding(...)`
- `getELFSymbolsForType(...)`

Formatting helpers:

- `getELFTypeString(...)`
- `getFlagString(...)`
- `getELFSegmentTypeString(...)`
- `getElfSegmentFlagString(...)`

## Input Analysis Helpers

Backflow helpers used by Input Analysis view:

- `getInputAnalysisOutputSectionVector()`
- `getInputAnalysisInputSectionVector()`
- `getInputAnalysisResolvedSymbolVector()`
- `getInputAnalysisInputIDsForInput(...)`
- `getInputAnalysisInputIDsForInputs(...)`
- `getInputAnalysisInputSectionsForInput(...)`
- `getInputAnalysisInputSectionsForInputs(...)`
- `getInputAnalysisResolvedSymbolsForInput(...)`
- `getInputAnalysisResolvedSymbolsForInputs(...)`
- `getInputAnalysisOutputSectionsForInput(...)`
- `getInputAnalysisOutputSectionsForInputs(...)`

## Diff API

`MapData` provides static output-section/symbol diff generation:

```cpp
auto diffs = DMFX::MapData::buildOutputSectionSymbolDiff(&oldData, &newData);
for (const auto &d : diffs) {
  // d.section_name, d.old_section_size, d.new_section_size
  // d.added_symbols / removed_symbols / modified_symbols
}
```

The result includes per-section size deltas and per-symbol added/removed/modified
entries for downstream UI or reporting.

## Build Labels

For view/window titles and reports:

- `getBuildString(path)` returns a human-readable build name derived from the
  map/ELF path.
