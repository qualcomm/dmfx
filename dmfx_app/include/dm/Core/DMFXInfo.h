//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CORE_DMFX_INFO_H
#define DM_CORE_DMFX_INFO_H

#include <dm/Core/MapData.h>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace DMFX {

class DMTimer;
class Logger;
class DMFXInfo {

public:
  typedef struct LogData {
    std::string category;
    std::string msg;
    std::string date;
    std::string time;
    std::string source_file;
    std::string source_function;
    int source_line = 0;
    int message_type = 0;
  } LogDataType;
  DMFXInfo();
  void recordTimer(DMTimer *T, DMTimer *Parent);
  void printTimers();
  void
  printAllTimers(std::unordered_map<DMTimer *, std::vector<DMTimer *>> &Map,
                 std::unordered_set<DMTimer *> &Visited, DMTimer *T,
                 uint32_t Indent);
  // Returns the root timer that starts on launch of DMFX and runs through
  // the usage.
  DMTimer *getDMFXBaseTimer();
  DMFX::Logger *getLogger() const { return Logger; }
  void recordLog(const LogDataType &);
  const std::vector<LogDataType> &getLogData() { return LogRecords; }
  const std::vector<DMTimer *> &getAllTimers() const { return Timers; }
  virtual ~DMFXInfo();

  void setModeSwitch(const bool switched) { ModeSwitched = switched; }

  bool isModeSwitched() { return ModeSwitched; }

  void updateOutputSectionExcludes(
      std::unordered_set<MapDataTypes::OutputSectionIDType> &IDs);
  void clearOutputSectionExcludes() { ExcludedOutputSectionIDs.clear(); }
  std::unordered_set<MapDataTypes::OutputSectionIDType> &getExcludeList() {
    return ExcludedOutputSectionIDs;
  }

private:
  // List of all timers.
  std::vector<DMTimer *> Timers;
  // DMTimer to Parent map.
  std::unordered_map<DMTimer *, DMTimer *> TimerParentMap;
  // Logger.
  DMFX::Logger *Logger = nullptr;
  // Log strings.
  std::vector<LogDataType> LogRecords;
  // Bool for DMFX's mode switch GUI <-> Pro.
  bool ModeSwitched = false;
  // Excluded Output Section IDs.
  std::unordered_set<MapDataTypes::OutputSectionIDType>
      ExcludedOutputSectionIDs;
};

} // Namespace DMFX

#endif // DM_CORE_DMFX_INFO_H
