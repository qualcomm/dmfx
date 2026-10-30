//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_OUTPUTSECTIONTABLEDATA_H
#define DM_WIDGETS_OUTPUTSECTIONTABLEDATA_H

#include <dm/Charts/MapViewData.h>
#include <dm/Core/MapData.h>

#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace DMFX {

class MapConfig;
class DMFXInfo;

// Output Section Table Data Class.
class OutputSectionTableData : public MapViewData {

public:
  OutputSectionTableData(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                         const DMFX::MapData *mapData);
  virtual ~OutputSectionTableData();
  bool prepareOutputSectionData();
  bool
  prepareOutputSectionData(std::vector<const DMFX::InputSection *> &sections);
  std::string getInputSectionName(const uint32_t id) const;
  std::vector<const DMFX::OutputSection *> getOutputSections() const;
  std::vector<uint64_t> getOutputSectionTableDataIDs() const;
  std::string getFromIndex(const uint32_t id) const;
  std::string getELFTypeString(uint32_t type) const;
  std::string getFlagString(uint32_t flag) const;
  bool hasData() const override;
  // Get a list of input section IDs for a given output section id
  const std::vector<uint64_t> &
  getInputSectionIDsForOutputSectionID(const uint64_t id) const;
  // Get a list of padding IDs for a given output section id
  const std::vector<MapDataTypes::PaddingIDType> &
  getPaddingIDsForOutputSectionID(
      const MapDataTypes::OutputSectionIDType id) const;
  // Get total padding size for a given output section id
  uint64_t getPaddingSizeForOutputSectionID(
      const MapDataTypes::OutputSectionIDType id) const;
  // Get a list of input sections for a given output section tableData id
  std::vector<const DMFX::InputSection *> &
  getInputSectionsForOutputSectionID(const uint64_t id);
  // Get a list of rule IDs for a given output section id
  const std::vector<uint32_t> &
  getRulesForOutputSectionID(const uint64_t id) const;
  // Get the output section IDs for a script file ID
  const std::unordered_set<MapDataTypes::OutputSectionIDType> &
  getOutputSectionIDsForScriptFileID(MapDataTypes::ScriptFileIDType id) const;
  const std::unordered_map<const DMFX::OutputSection *, uint64_t> &
  getSizeMap() {
    return SizeMap;
  }
  // Update output section to contribution size map.
  void updateSizeMap(
      const std::unordered_map<const DMFX::OutputSection *,
                               std::vector<const DMFX::InputSection *>>
          &sectionsMap);

private:
  const DMFX::MapData *mapData = nullptr;
  std::vector<const DMFX::OutputSection *> outputSections;
  std::vector<uint64_t> outputSectionTableDataIDs;
  // Stores the input sections in case of backflows for clicked output section
  std::vector<const DMFX::InputSection *> inputSecs;
  // Stores the input section propagated from input analysis window
  std::unordered_set<const DMFX::InputSection *> inputSectionsFromInputAnalysis;
  // Map of output sections to size from selected input files.
  std::unordered_map<const DMFX::OutputSection *, uint64_t> SizeMap;
  // Map of output section ids to total padding size.
  std::unordered_map<MapDataTypes::OutputSectionIDType, uint64_t>
      PaddingSizeByOutputSectionID;

  void updatePaddingSizeMap();
};

} // Namespace DMFX

#endif // DM_WIDGETS_OUTPUTSECTIONTABLEDATA_H
