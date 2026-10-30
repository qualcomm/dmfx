//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_INPUTSECTIONSTABLEDATA_H
#define DM_WIDGETS_INPUTSECTIONSTABLEDATA_H

#include <dm/Charts/MapViewData.h>
#include <dm/Core/MapData.h>

#include <cstdint>
#include <string>
#include <vector>

namespace DMFX {

class DMFXInfo;
class MapConfig;

class InputSectionsTableData : public MapViewData {
public:
  struct Row {
    uint64_t id = 0;
    std::string inputSection;
    uint64_t size = 0;
    uint64_t virtualAddress = 0;
    uint64_t physicalAddress = 0;
    std::string type;
    std::string flags;
    std::string outputSection;
    std::string inputFile;
    std::string archive;
  };

  InputSectionsTableData(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                         const DMFX::MapData *mapData);
  virtual ~InputSectionsTableData();

  bool prepareInputSectionsData();
  const std::vector<Row> &getRows() const;
  bool hasData() const override;

private:
  void sortRowsBySize();

  const DMFX::MapData *MapData = nullptr;
  std::vector<Row> Rows;
  bool Prepared = false;
};

} // namespace DMFX

#endif // DM_WIDGETS_INPUTSECTIONSTABLEDATA_H
