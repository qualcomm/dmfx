//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Support/MsgHandler.h>
#include <dm/Support/Timer.h>
#include <iomanip>
#include <iostream>

using namespace DMFX;

DMTimer::DMTimer(DMFXContext &Context, std::string Name,
                 std::string Description)
    : QObject(), Name(Name), Description(Description) {
  ContextInfo = Context.getContextInfo();
}

DMTimer::~DMTimer() {
#ifdef DEBUG_DMFX
  std::cerr << "\nDestroying ***" << getName() << "*** DMTimer\n";
#endif
  stop();
}

bool DMTimer::start() {
  if (isRunning())
    return true;
  StartTime = std::chrono::steady_clock::now();
  TimerState = true;
  return true;
}

bool DMTimer::stop() {
  if (!isRunning())
    return true;
  TotalTime += std::chrono::steady_clock::now() - StartTime;
  TimerState = false;
  return true;
}

void DMTimer::print() {
  ASSERT(!isRunning(), "DMTimer " + Name + " is already running");
  std::cout << "Time-> ";
  std::cout << std::setprecision(3) << TotalTime.count() << "s ";
  std::cout << Name;
  if (!Description.empty())
    std::cout << " ( " << Description << " ) "
              << " [ Context: " << ContextInfo << "] ";
  std::cout << "\n";
}

#include <dm/Support/moc_Timer.cpp>
