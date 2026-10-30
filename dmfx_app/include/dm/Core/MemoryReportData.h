// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef DM_CORE_MEMORYREPORTDATA_H
#define DM_CORE_MEMORYREPORTDATA_H

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace DMFX {

class MapData;

class MemoryReportData {
public:
  struct Section {
    uint64_t id = 0;
    std::string name;
    std::string type;
    std::string mapping;
    uint64_t virtualAddress = 0;
    uint64_t physicalAddress = 0;
    uint64_t size = 0;
    bool consumesMemory = false;
    bool addressInRegion = false;
  };

  struct Region {
    uint32_t id = 0;
    std::string name;
    std::string attributes;
    uint64_t origin = 0;
    uint64_t length = 0;
    uint64_t usedBytes = 0;
    uint64_t freeBytes = 0;
    uint64_t overflowBytes = 0;
    bool totalOverflow = false;
    uint64_t unavailableAddressCount = 0;
    std::map<std::string, uint64_t> sizeByType;
    std::map<uint64_t, uint64_t> sizeByInput;
    std::vector<Section> sections;
  };

  explicit MemoryReportData(const MapData *mapData);
  bool prepareData();
  bool hasData() const;
  const std::vector<Region> &getRegions() const;
  const std::vector<Section> &getUnmappedSections() const;

private:
  const MapData *Data = nullptr;
  std::vector<Region> Regions;
  std::vector<Section> UnmappedSections;
};

} // namespace DMFX

#endif
