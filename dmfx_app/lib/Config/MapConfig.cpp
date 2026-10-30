//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Charts/DMFXStatusBar.h>
#include <dm/Config/MapConfig.h>
#include <dm/Config/Version.h>
#include <thread>

using namespace DMFX;

MapConfig::MapConfig() {
  Options = std::make_unique<MapOptions>();
  CurrentState = new DMFXState();
  NumThreads = std::thread::hardware_concurrency();
}

MapConfig::~MapConfig() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying MapConfig\n";
#endif
  delete CurrentState;
}

std::string MapConfig::getMapFileName() const { return mapFile; }

void MapConfig::setMapFileName(std::string map) { mapFile = map; }

std::string MapConfig::getELFFileName() const { return elfFile; }

void MapConfig::setELFFileName(std::string elf) { elfFile = elf; }

bool MapConfig::hasELFFile() const { return !elfFile.empty(); }

std::string MapConfig::getArchiveFileName() const { return archiveFile; }

void MapConfig::setArchiveFileName(std::string archive) {
  archiveFile = archive;
}

bool MapConfig::hasArchiveFile() const { return !archiveFile.empty(); }

void MapConfig::setProMode(bool mode) { ProMode = mode; }

bool MapConfig::isProMode() const { return ProMode; }

void MapConfig::setGUIMode(bool mode) { GUIMode = mode; }

bool MapConfig::isGUIMode() const { return GUIMode; }

bool MapConfig::hasMapFile() const { return !mapFile.empty(); }

bool MapConfig::isDockingEnabled() const { return DockedMode; }

void MapConfig::enableDocking(bool enabled) { DockedMode = enabled; }

MapOptions *MapConfig::getOptions() const { return Options.get(); }

uint32_t MapConfig::getThreadCount() const { return NumThreads; }

bool MapConfig::setThreadCount(uint32_t threadCount) {
  if (!threadCount)
    return false;
  NumThreads = threadCount;
  return true;
}

DMFXState *MapConfig::getDMFXState() const { return CurrentState; }

std::string MapConfig::getJSONFileName() const { return JSONFile; }

void MapConfig::setJSONFileName(std::string JSONFile) {
  this->JSONFile = JSONFile;
}

std::string MapConfig::getObjectFileIndexJSONName() const {
  return ObjectIndexJSONFile;
}

void MapConfig::setObjectFileIndexJSONName(std::string objectIndexJSONFile) {
  ObjectIndexJSONFile = objectIndexJSONFile;
}

void MapConfig::setShowTimingStats(const bool ShowTimingStats) {
  this->ShowTimingStats = ShowTimingStats;
}

bool MapConfig::showTimingStats() const { return ShowTimingStats; }
