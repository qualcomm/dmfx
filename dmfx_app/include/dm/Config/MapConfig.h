//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CONFIG_MAPCONFIG_H
#define DM_CONFIG_MAPCONFIG_H

#include <dm/Config/DMFXState.h>
#include <dm/Config/MapOptions.h>
#include <dm/Config/Version.h>
#include <memory>
#include <string>

#if !defined(NDEBUG)
#define DEBUG_DMFX
#include <iostream>
#endif

namespace DMFX {

class DMFXStatusBar;

// Flavor of DMFX.
enum class Flavor : int {
  GUI,
  Pro,
  Console,
  Diff,
  Invalid,
};

// Configuration container for DMFX.
class MapConfig {

public:
  MapConfig();
  ~MapConfig();

  std::string getMapFileName() const;
  void setMapFileName(std::string map);
  std::string getELFFileName() const;
  void setELFFileName(std::string elf);
  bool hasELFFile() const;
  std::string getArchiveFileName() const;
  void setArchiveFileName(std::string archive);
  bool hasArchiveFile() const;
  void setProMode(bool mode);
  bool isProMode() const;
  void setGUIMode(bool mode);
  bool isGUIMode() const;
  bool hasMapFile() const;
  bool isDockingEnabled() const;
  void enableDocking(bool enabled);
  MapOptions *getOptions() const;
  uint32_t getThreadCount() const;
  bool setThreadCount(uint32_t threadCount);
  DMFXState *getDMFXState() const;
  std::string getJSONFileName() const;
  void setJSONFileName(std::string JSONFile);
  std::string getObjectFileIndexJSONName() const;
  void setObjectFileIndexJSONName(std::string objectIndexJSONFile);
  void setShowTimingStats(const bool ShowTimingStats);
  bool showTimingStats() const;

protected:
  std::string mapFile;
  std::string elfFile;
  std::string archiveFile;
  bool ProMode = false;
  bool GUIMode = false;
  // dock mode defaults to disabled.
  bool DockedMode = false;
  std::unique_ptr<MapOptions> Options = nullptr;
  DMFXState *CurrentState = nullptr;
  std::string JSONFile;
  uint32_t NumThreads;
  // TODO: Other JSON files/indexes to be added.
  std::string ObjectIndexJSONFile;
  // Timing stats printing switch.
  bool ShowTimingStats = false;
};

} // Namespace DMFX

#endif // DM_CONFIG_MAPCONFIG_H
