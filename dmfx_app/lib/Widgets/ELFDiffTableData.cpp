//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Core/MapData.h>
#include <dm/Widgets/ELFDiffTableData.h>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <sstream>
#include <string_view>
#include <tuple>
#include <utility>

using namespace DMFX;

namespace {

struct FieldValue {
  std::string field;
  std::string value;
  uint64_t numericValue = 0;
  bool hasNumericValue = false;
};

struct RecordData {
  std::string label;
  std::vector<FieldValue> fields;
};

struct RecordPair {
  RecordData oldRecord;
  RecordData newRecord;
  bool hasOldRecord = false;
  bool hasNewRecord = false;
};

struct EntryGroup {
  std::string key;
  std::string record;
  uint64_t sortSize = 0;
  std::vector<ELFDiffTableData::Entry> entries;
};

std::string decimalValue(uint64_t value) { return std::to_string(value); }

std::string hexValue(uint64_t value) {
  std::ostringstream stream;
  stream << "0x" << std::uppercase << std::hex << value;
  return stream.str();
}

std::string numberWithName(uint64_t number, const std::string &name) {
  if (name.empty())
    return decimalValue(number);
  return name + " (" + decimalValue(number) + ")";
}

FieldValue textField(const std::string &field, const std::string &value) {
  return FieldValue{field, value, 0, false};
}

FieldValue numberField(const std::string &field, uint64_t value) {
  return FieldValue{field, decimalValue(value), value, true};
}

FieldValue hexField(const std::string &field, uint64_t value) {
  return FieldValue{field, hexValue(value), value, true};
}

FieldValue namedNumberField(const std::string &field, uint64_t value,
                            const std::string &name) {
  return FieldValue{field, numberWithName(value, name), value, true};
}

bool isSizeField(const std::string &field) {
  return field.find("Size") != std::string::npos;
}

std::string displayNameOrIndex(const std::string &name, uint64_t index,
                               const std::string &fallbackPrefix) {
  if (!name.empty())
    return name;
  return fallbackPrefix + " " + decimalValue(index);
}

std::string_view normalizeSectionName(std::string_view name) {
  if (!name.empty() && name.front() == '.')
    return name.substr(1);
  return name;
}

bool hasDotDebugPrefix(std::string_view name) {
  return name.rfind(".debug", 0) == 0;
}

bool isDebugSectionName(std::string_view name) {
  return normalizeSectionName(name).rfind("debug", 0) == 0;
}

std::string makeOccurrenceKey(const std::string &baseKey,
                              std::map<std::string, uint64_t> &counts) {
  const uint64_t occurrence = counts[baseKey]++;
  return baseKey + "#" + decimalValue(occurrence);
}

void addFieldsForRecord(
    std::map<std::string, std::pair<const FieldValue *, const FieldValue *>>
        &fields,
    const RecordData &record, bool isOldRecord) {
  for (const auto &field : record.fields) {
    auto &fieldPair = fields[field.field];
    if (isOldRecord)
      fieldPair.first = &field;
    else
      fieldPair.second = &field;
  }
}

uint64_t getRecordSortSize(
    const std::map<std::string,
                   std::pair<const FieldValue *, const FieldValue *>> &fields) {
  uint64_t sortSize = 0;

  for (const auto &[fieldName, fieldPair] : fields) {
    if (!isSizeField(fieldName))
      continue;

    if (fieldPair.first && fieldPair.first->hasNumericValue)
      sortSize = std::max(sortSize, fieldPair.first->numericValue);
    if (fieldPair.second && fieldPair.second->hasNumericValue)
      sortSize = std::max(sortSize, fieldPair.second->numericValue);
  }

  return sortSize;
}

void appendEntriesFromRecordPairs(
    const std::map<std::string, RecordPair> &pairs,
    std::vector<ELFDiffTableData::Entry> &entries) {
  entries.clear();
  std::vector<EntryGroup> entryGroups;

  for (const auto &[key, pair] : pairs) {
    std::map<std::string, std::pair<const FieldValue *, const FieldValue *>>
        fields;
    if (pair.hasOldRecord)
      addFieldsForRecord(fields, pair.oldRecord, true);
    if (pair.hasNewRecord)
      addFieldsForRecord(fields, pair.newRecord, false);

    const std::string recordLabel =
        pair.hasOldRecord ? pair.oldRecord.label : pair.newRecord.label;
    const uint64_t recordSortSize = getRecordSortSize(fields);

    EntryGroup entryGroup;
    entryGroup.key = key;
    entryGroup.record = recordLabel;
    entryGroup.sortSize = recordSortSize;

    for (const auto &[fieldName, fieldPair] : fields) {
      const FieldValue *oldField = fieldPair.first;
      const FieldValue *newField = fieldPair.second;
      const std::string oldValue = oldField ? oldField->value : std::string{};
      const std::string newValue = newField ? newField->value : std::string{};
      const bool changed = oldValue != newValue;
      bool sizeReduction = false;
      if (changed && isSizeField(fieldName)) {
        const uint64_t oldNumber =
            oldField && oldField->hasNumericValue ? oldField->numericValue : 0;
        const uint64_t newNumber =
            newField && newField->hasNumericValue ? newField->numericValue : 0;
        sizeReduction = oldNumber > newNumber;
      }
      entryGroup.entries.push_back(ELFDiffTableData::Entry{
          recordLabel, fieldName, oldValue, newValue, changed, sizeReduction,
          isSizeField(fieldName), oldField && oldField->hasNumericValue,
          newField && newField->hasNumericValue,
          oldField ? oldField->numericValue : 0,
          newField ? newField->numericValue : 0, recordSortSize, 0});
    }
    entryGroups.push_back(std::move(entryGroup));
  }

  std::sort(entryGroups.begin(), entryGroups.end(),
            [](const EntryGroup &lhs, const EntryGroup &rhs) {
              const auto lhsKey = std::make_tuple(
                  std::numeric_limits<uint64_t>::max() - lhs.sortSize,
                  lhs.record, lhs.key);
              const auto rhsKey = std::make_tuple(
                  std::numeric_limits<uint64_t>::max() - rhs.sortSize,
                  rhs.record, rhs.key);
              return lhsKey < rhsKey;
            });

  for (uint64_t recordGroup = 0; recordGroup < entryGroups.size();
       ++recordGroup) {
    for (auto entry : entryGroups[recordGroup].entries) {
      entry.recordGroup = recordGroup;
      entries.push_back(std::move(entry));
    }
  }
}

RecordData
makeOutputSectionRecord(const DMFX::MapData::OutputSectionELFInfo &section,
                        const DMFX::MapData *mapData) {
  RecordData record;
  record.label = displayNameOrIndex(section.name, section.index, "Section");
  const std::string typeName =
      mapData ? mapData->getELFTypeString(section.output_section_type)
              : std::string{};
  const std::string flagName =
      mapData ? mapData->getFlagString(
                    static_cast<uint32_t>(section.output_section_permissions))
              : std::string{};
  record.fields = {
      textField("Name", section.name),
      numberField("Index", section.index),
      hexField("Virtual Address", section.virtual_address),
      hexField("Offset", section.output_section_offset),
      numberField("Size", section.output_section_size),
      namedNumberField("Type", section.output_section_type, typeName),
      namedNumberField("Flags", section.output_section_permissions, flagName),
      numberField("Alignment", section.output_section_alignment),
      numberField("Entry Size", section.entry_size),
      numberField("Link", section.link_index),
      numberField("Info", section.section_info)};
  return record;
}

RecordData makeProgramHeaderRecord(
    const DMFX::MapData::ProgramHeaderELFInfo &programHeader,
    const DMFX::MapData *mapData) {
  RecordData record;
  record.label = "Program Header " + decimalValue(programHeader.index);
  const std::string typeName =
      !programHeader.type_name.empty()
          ? programHeader.type_name
          : (mapData ? mapData->getELFSegmentTypeString(programHeader.type)
                     : std::string{});
  const std::string flagName =
      mapData ? mapData->getElfSegmentFlagString(programHeader.flags)
              : std::string{};
  record.fields = {numberField("Index", programHeader.index),
                   namedNumberField("Type", programHeader.type, typeName),
                   hexField("Offset", programHeader.offset),
                   hexField("Virtual Address", programHeader.virtual_address),
                   hexField("Physical Address", programHeader.physical_address),
                   numberField("File Size", programHeader.file_size),
                   numberField("Memory Size", programHeader.memory_size),
                   namedNumberField("Flags", programHeader.flags, flagName),
                   numberField("Alignment", programHeader.alignment)};
  return record;
}

RecordData makeSymbolRecord(const DMFX::MapData::SymbolELFInfo &symbol) {
  RecordData record;
  record.label = displayNameOrIndex(symbol.name, symbol.index, "Symbol");
  record.fields = {
      textField("Name", symbol.name),
      numberField("Index", symbol.index),
      hexField("Value", symbol.value),
      numberField("Size", symbol.size),
      namedNumberField("Binding", symbol.binding, symbol.binding_name),
      namedNumberField("Type", symbol.type, symbol.type_name),
      numberField("Other", symbol.other),
      textField("Section", symbol.section_name),
      numberField("Section Index", symbol.section_index)};
  return record;
}

std::string sectionBaseKey(const DMFX::MapData::OutputSectionELFInfo &section) {
  return displayNameOrIndex(section.name, section.index, "Section");
}

std::string
programHeaderBaseKey(const DMFX::MapData::ProgramHeaderELFInfo &programHeader) {
  return decimalValue(programHeader.index);
}

std::string symbolBaseKey(const DMFX::MapData::SymbolELFInfo &symbol) {
  if (!symbol.name.empty())
    return symbol.name;
  return decimalValue(symbol.index);
}

bool isDebugSymbol(const DMFX::MapData::SymbolELFInfo &symbol) {
  return hasDotDebugPrefix(symbol.name) ||
         isDebugSectionName(symbol.section_name);
}

} // namespace

ELFDiffTableData::ELFDiffTableData(const DMFX::MapData *oldMapData,
                                   const DMFX::MapData *newMapData)
    : MapViewData(), OldMapData(oldMapData), NewMapData(newMapData) {}

ELFDiffTableData::~ELFDiffTableData() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying ELFDiffTableData\n";
#endif
}

bool ELFDiffTableData::prepareELFDiffData() {
  std::map<std::string, RecordPair> sectionPairs;
  std::map<std::string, uint64_t> oldSectionCounts;
  std::map<std::string, uint64_t> newSectionCounts;
  if (OldMapData) {
    for (const auto &section : OldMapData->getELFOutputSectionInfo()) {
      if (isDebugSectionName(section.name))
        continue;
      auto &pair = sectionPairs[makeOccurrenceKey(sectionBaseKey(section),
                                                  oldSectionCounts)];
      pair.oldRecord = makeOutputSectionRecord(section, OldMapData);
      pair.hasOldRecord = true;
    }
  }
  if (NewMapData) {
    for (const auto &section : NewMapData->getELFOutputSectionInfo()) {
      if (isDebugSectionName(section.name))
        continue;
      auto &pair = sectionPairs[makeOccurrenceKey(sectionBaseKey(section),
                                                  newSectionCounts)];
      pair.newRecord = makeOutputSectionRecord(section, NewMapData);
      pair.hasNewRecord = true;
    }
  }
  appendEntriesFromRecordPairs(sectionPairs, OutputSectionEntries);

  std::map<std::string, RecordPair> programHeaderPairs;
  std::map<std::string, uint64_t> oldProgramHeaderCounts;
  std::map<std::string, uint64_t> newProgramHeaderCounts;
  if (OldMapData) {
    for (const auto &programHeader : OldMapData->getELFProgramHeaderInfo()) {
      auto &pair = programHeaderPairs[makeOccurrenceKey(
          programHeaderBaseKey(programHeader), oldProgramHeaderCounts)];
      pair.oldRecord = makeProgramHeaderRecord(programHeader, OldMapData);
      pair.hasOldRecord = true;
    }
  }
  if (NewMapData) {
    for (const auto &programHeader : NewMapData->getELFProgramHeaderInfo()) {
      auto &pair = programHeaderPairs[makeOccurrenceKey(
          programHeaderBaseKey(programHeader), newProgramHeaderCounts)];
      pair.newRecord = makeProgramHeaderRecord(programHeader, NewMapData);
      pair.hasNewRecord = true;
    }
  }
  appendEntriesFromRecordPairs(programHeaderPairs, ProgramHeaderEntries);

  std::map<std::string, RecordPair> symbolPairs;
  std::map<std::string, uint64_t> oldSymbolCounts;
  std::map<std::string, uint64_t> newSymbolCounts;
  if (OldMapData) {
    for (const auto &symbol : OldMapData->getELFSymbolInfo()) {
      if (isDebugSymbol(symbol))
        continue;
      auto &pair = symbolPairs[makeOccurrenceKey(symbolBaseKey(symbol),
                                                 oldSymbolCounts)];
      pair.oldRecord = makeSymbolRecord(symbol);
      pair.hasOldRecord = true;
    }
  }
  if (NewMapData) {
    for (const auto &symbol : NewMapData->getELFSymbolInfo()) {
      if (isDebugSymbol(symbol))
        continue;
      auto &pair = symbolPairs[makeOccurrenceKey(symbolBaseKey(symbol),
                                                 newSymbolCounts)];
      pair.newRecord = makeSymbolRecord(symbol);
      pair.hasNewRecord = true;
    }
  }
  appendEntriesFromRecordPairs(symbolPairs, SymbolEntries);

  return hasData();
}

const std::vector<ELFDiffTableData::Entry> &
ELFDiffTableData::getEntries(Category category) const {
  switch (category) {
  case Category::OutputSections:
    return OutputSectionEntries;
  case Category::ProgramHeaders:
    return ProgramHeaderEntries;
  case Category::Symbols:
    return SymbolEntries;
  }
  return OutputSectionEntries;
}

bool ELFDiffTableData::hasData() const {
  return !OutputSectionEntries.empty() || !ProgramHeaderEntries.empty() ||
         !SymbolEntries.empty();
}
