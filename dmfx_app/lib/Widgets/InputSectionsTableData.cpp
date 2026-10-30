//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Widgets/InputSectionsTableData.h>

#include <algorithm>
#include <utility>

using namespace DMFX;

InputSectionsTableData::InputSectionsTableData(const MapConfig *,
                                               DMFX::DMFXInfo *,
                                               const DMFX::MapData *mapData)
    : MapViewData(), MapData(mapData) {}

bool InputSectionsTableData::prepareInputSectionsData() {
  // Loaded MapData is immutable; repaint/formatting need not rebuild rows.
  if (Prepared)
    return hasData();
  Rows.clear();
  if (!MapData)
    return false;

  const auto &inputSections = MapData->getInputSectionVector();
  Rows.reserve(inputSections.size());

  for (size_t index = 0; index < inputSections.size(); ++index) {
    const auto &inputSection = inputSections[index];
    const std::string sectionName = MapData->getInputSectionName(inputSection);
    if (sectionName.empty())
      continue;

    Row row;
    row.id = static_cast<uint64_t>(index);
    row.inputSection = sectionName;
    row.size = inputSection.section_size;
    row.virtualAddress = inputSection.virtual_address;
    row.physicalAddress = inputSection.physical_address;
    row.type = MapData->getELFTypeString(inputSection.elf_section_type);
    row.flags = MapData->getFlagString(inputSection.elf_section_flag);
    row.outputSection = MapData->getOutputSectionNameFromID(
        static_cast<MapDataTypes::OutputSectionIDType>(
            inputSection.output_section_id));
    row.inputFile = MapData->getInputFileNameFromID(
        static_cast<MapDataTypes::InputTableIDType>(
            inputSection.input_file_id));
    row.archive = MapData->getArchiveNameFromInputFileID(
        static_cast<MapDataTypes::InputTableIDType>(
            inputSection.input_file_id));
    Rows.push_back(std::move(row));
  }

  sortRowsBySize();
  Prepared = true;
  return hasData();
}

void InputSectionsTableData::sortRowsBySize() {
  std::stable_sort(Rows.begin(), Rows.end(),
                   [](const Row &lhs, const Row &rhs) {
                     if (lhs.size != rhs.size)
                       return lhs.size > rhs.size;
                     if (lhs.inputSection != rhs.inputSection)
                       return lhs.inputSection < rhs.inputSection;
                     return lhs.id < rhs.id;
                   });
}

const std::vector<InputSectionsTableData::Row> &
InputSectionsTableData::getRows() const {
  return Rows;
}

bool InputSectionsTableData::hasData() const { return !Rows.empty(); }

InputSectionsTableData::~InputSectionsTableData() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying InputSectionsTableData\n";
#endif
}
