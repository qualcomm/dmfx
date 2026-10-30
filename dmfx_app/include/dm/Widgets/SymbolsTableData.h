// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef DM_WIDGETS_SYMBOLSTABLEDATA_H
#define DM_WIDGETS_SYMBOLSTABLEDATA_H

#include <dm/Charts/MapViewData.h>
#include <dm/Core/MapData.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <unordered_map>
#include <vector>

namespace DMFX {

class DMFXInfo;
class MapConfig;

class SymbolsTableData : public MapViewData {
public:
  struct Row {
    uint64_t id = 0;
    uint64_t outputSectionID = std::numeric_limits<uint64_t>::max();
    uint64_t inputSectionID = std::numeric_limits<uint64_t>::max();
    std::string name;
    uint64_t size = 0;
    uint64_t value = 0;
    std::string type;
    std::string binding;
    std::string outputSection;
    std::string inputSection;
    std::string inputFile;
    std::string archive;
  };

  SymbolsTableData(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                   const DMFX::MapData *mapData);
  virtual ~SymbolsTableData();

  bool prepareSymbolsData();
  const std::vector<Row> &getRows() const;
  const std::vector<size_t> &getRowIndicesForOutputSection(uint64_t id) const;
  bool hasData() const override;

private:
  void appendMapSymbols();
  void appendELFSymbols();
  void sortRowsBySize();

  const DMFX::MapData *MapData = nullptr;
  std::vector<Row> Rows;
  std::unordered_map<uint64_t, std::vector<size_t>> RowsByOutputSection;
  bool Prepared = false;
};

} // namespace DMFX

#endif // DM_WIDGETS_SYMBOLSTABLEDATA_H
