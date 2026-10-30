// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include <dm/Widgets/SymbolsTableData.h>

#include <algorithm>
#include <utility>

using namespace DMFX;

SymbolsTableData::SymbolsTableData(const MapConfig *, DMFX::DMFXInfo *,
                                   const DMFX::MapData *mapData)
    : MapViewData(), MapData(mapData) {}

bool SymbolsTableData::prepareSymbolsData() {
  // MapData loads once per instance. Reuse immutable display rows across
  // construction and rendering; MapOptions formatting remains in the view.
  if (Prepared)
    return hasData();
  Rows.clear();
  if (!MapData)
    return false;

  appendMapSymbols();
  if (Rows.empty())
    appendELFSymbols();

  sortRowsBySize();
  std::unordered_map<uint64_t, std::vector<size_t>> rowsByOutputSection;
  for (size_t index = 0; index < Rows.size(); ++index)
    rowsByOutputSection[Rows[index].outputSectionID].push_back(index);
  RowsByOutputSection.swap(rowsByOutputSection);
  Prepared = true;
  return hasData();
}

void SymbolsTableData::appendMapSymbols() {
  const auto &symbols = MapData->getResolvedSymbolVector();
  Rows.reserve(symbols.size());

  for (size_t index = 0; index < symbols.size(); ++index) {
    const auto &symbol = symbols[index];
    const std::string symbolName = MapData->getSymbolName(symbol);
    if (symbolName.empty())
      continue;

    Row row;
    row.id = static_cast<uint64_t>(index);
    row.inputSectionID = symbol.input_section_id;
    row.name = symbolName;
    row.size = symbol.symbol_size;
    row.value = symbol.symbol_value;
    row.type = MapData->getSymbolTypeString(symbol);
    row.binding = MapData->getSymbolBindingString(symbol);
    row.inputSection = MapData->getInputSectionNameFromID(
        static_cast<MapDataTypes::InputSectionIDType>(symbol.input_section_id));
    row.inputFile = MapData->getInputFileNameFromID(
        static_cast<MapDataTypes::InputTableIDType>(symbol.input_file_id));
    row.archive = MapData->getArchiveNameFromInputFileID(
        static_cast<MapDataTypes::InputTableIDType>(symbol.input_file_id));

    if (const auto *inputSection = MapData->getInputSectionFromID(
            static_cast<MapDataTypes::InputSectionIDType>(
                symbol.input_section_id))) {
      row.outputSectionID = inputSection->output_section_id;
      row.outputSection = MapData->getOutputSectionNameFromID(
          static_cast<MapDataTypes::OutputSectionIDType>(
              inputSection->output_section_id));
    }

    Rows.push_back(std::move(row));
  }
}

void SymbolsTableData::appendELFSymbols() {
  const auto &symbols = MapData->getELFSymbolInfo();
  Rows.reserve(Rows.size() + symbols.size());

  for (const auto &symbol : symbols) {
    Row row;
    row.id = symbol.index;
    row.name = symbol.name.empty() ? "<?>" : symbol.name;
    row.size = symbol.size;
    row.value = symbol.value;
    row.type = symbol.type_name;
    row.binding = symbol.binding_name;
    row.outputSectionID = symbol.section_index;
    row.outputSection = symbol.section_name;
    Rows.push_back(std::move(row));
  }
}

void SymbolsTableData::sortRowsBySize() {
  std::stable_sort(Rows.begin(), Rows.end(),
                   [](const Row &lhs, const Row &rhs) {
                     if (lhs.size != rhs.size)
                       return lhs.size > rhs.size;
                     if (lhs.name != rhs.name)
                       return lhs.name < rhs.name;
                     return lhs.id < rhs.id;
                   });
}

const std::vector<SymbolsTableData::Row> &SymbolsTableData::getRows() const {
  return Rows;
}

bool SymbolsTableData::hasData() const { return !Rows.empty(); }

const std::vector<size_t> &
SymbolsTableData::getRowIndicesForOutputSection(uint64_t id) const {
  static const std::vector<size_t> empty;
  const auto found = RowsByOutputSection.find(id);
  return found == RowsByOutputSection.end() ? empty : found->second;
}

SymbolsTableData::~SymbolsTableData() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SymbolsTableData\n";
#endif
}
