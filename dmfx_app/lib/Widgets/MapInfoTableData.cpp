//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Core/MapData.h>
#include <dm/Widgets/MapInfoTableData.h>

using namespace DMFX;

MapInfoTableData::MapInfoTableData(const DMFX::MapData *mapData)
    : MapViewData(), MapData(mapData) {
  prepare();
}

void MapInfoTableData::prepare() {
  Rows.clear();
  if (!MapData)
    return;
  const DMFX::MapData::MapHeader &h = MapData->getMapFile().header;

  auto add = [&](const char *field, const std::string &val) {
    if (!val.empty())
      Rows.push_back({field, val});
  };
  auto addU = [&](const char *field, uint64_t val) {
    Rows.push_back({field, std::to_string(val)});
  };

  add("Vendor", h.vendor_name);
  add("Version", h.version_info);
  add("Map Version", h.map_file_major_minor_version);
  add("Architecture", h.architecture_name);
  add("Target Vendor", h.target_vendor_name);
  add("OS", h.os_name);
  add("CPU Arch Version", h.cpu_arch_version);
  add("Target Triple", h.target_triple);
  add("Target Emulation", h.target_emulation);
  add("Link Type", h.link_type);
  add("Linker Command Line", h.linker_command_line);
  add("Launch Directory", h.link_launch_directory);
  addU("Address Size", h.address_size);
  addU("Max GP Size", h.max_gp_size);
  addU("ABI Page Size", h.abi_page_size);
}

bool MapInfoTableData::hasData() const { return !Rows.empty(); }

MapInfoTableData::~MapInfoTableData() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying MapInfoTableData\n";
#endif
}
