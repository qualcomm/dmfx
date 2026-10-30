//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_SUPPORT_TIMER_H
#define DM_SUPPORT_TIMER_H

#include <QObject>
#include <chrono>

namespace DMFX {

class DMFXContext;
class MapConfig;

// DMTimer can be used to print the timing details of a function.
class DMTimer : public QObject {
  Q_OBJECT
public:
  // DMTimer Name and Description.
  DMTimer(DMFXContext &Context, std::string Name, std::string Description = "");

  ~DMTimer();

  bool start();

  bool stop();

  bool clear();

  void print();

  bool isGroup() { return false; }

  bool isRunning() const { return TimerState; }

  std::string getName() const { return Name; }

  std::string getDescription() const { return Description; }

  const std::chrono::duration<double> &getTimerTotal() const {
    return TotalTime;
  }

  const std::chrono::steady_clock::time_point &getStartTime() const {
    return StartTime;
  }

private:
  // DMTimer is true for a running timer and false for stopped.
  bool TimerState = false;
  std::string Name;
  std::string Description;
  std::chrono::duration<double> TotalTime;
  std::chrono::steady_clock::time_point StartTime;
  std::string ContextInfo;
};

} // Namespace DMFX

#endif // DM_SUPPORT_DMFXTIMER_H
