//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Core/DMFXInfo.h>
#include <dm/Support/Logger.h>
#include <dm/Support/MsgHandler.h>
#include <dm/Support/Timer.h>
#include <iostream>
#include <memory>

using namespace DMFX;

DMFX::DMFXInfo::DMFXInfo() { Logger = new DMFX::Logger(); }

DMFX::DMFXInfo::~DMFXInfo() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying DMFXInfo\n";
#endif
  for (auto &T : Timers)
    if (T)
      delete T;
  TimerParentMap.clear();
  delete Logger;
}

void DMFX::DMFXInfo::updateOutputSectionExcludes(
    std::unordered_set<MapDataTypes::OutputSectionIDType> &IDs) {
  ExcludedOutputSectionIDs.insert(IDs.begin(), IDs.end());
}

DMTimer *DMFX::DMFXInfo::getDMFXBaseTimer() {
  if (Timers.size())
    return Timers[0];
  return nullptr;
}

void DMFX::DMFXInfo::recordTimer(DMTimer *T, DMTimer *Parent) {
  if (std::find(Timers.begin(), Timers.end(), T) == Timers.end())
    Timers.push_back(T);

  DMTimer *HasParent = TimerParentMap[T];
  if (HasParent) {
    ASSERT(0, "DMTimer already has parent");
    return;
  }
  TimerParentMap[T] = Parent;
}

void DMFX::DMFXInfo::printTimers() {
  std::cout << "\n*****DMFX Timing Statistics (seconds)*****\n\n";
  std::unordered_map<DMTimer *, std::vector<DMTimer *>> ParentToChildMap;
  std::unordered_set<DMTimer *> Visited;
  for (auto *timer : Timers)
    ParentToChildMap[timer];
  for (auto &M : TimerParentMap) {
    DMTimer *Parent = nullptr;
    Parent = M.second;
    if (Parent) {
      if (ParentToChildMap.find(Parent) == ParentToChildMap.end())
        ParentToChildMap[Parent];
      ParentToChildMap[Parent].push_back(M.first);
    } else {
      Parent = M.first;
      if (Parent && ParentToChildMap.find(Parent) == ParentToChildMap.end())
        ParentToChildMap[Parent];
    }
  }
  for (auto *timer : Timers)
    printAllTimers(ParentToChildMap, Visited, timer, 0);
}

void DMFX::DMFXInfo::printAllTimers(
    std::unordered_map<DMTimer *, std::vector<DMTimer *>> &Map,
    std::unordered_set<DMTimer *> &Visited, DMTimer *T, uint32_t Indent) {
  if (Visited.count(T))
    return;
  Visited.insert(T);
  std::cout << "#";
  for (uint32_t j = 0; j < Indent; ++j)
    std::cout << "   ";
  T->print();
  for (auto &P : Map[T])
    printAllTimers(Map, Visited, P, Indent + 1);
}

void DMFX::DMFXInfo::recordLog(const DMFX::DMFXInfo::LogDataType &log) {
  LogRecords.push_back(log);
}
