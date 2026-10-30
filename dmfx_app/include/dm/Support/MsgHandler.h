//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_SUPPORT_MSGHANDLER_H
#define DM_SUPPORT_MSGHANDLER_H

#include <sstream>
#include <string>

#include <dm/Support/Logger.h>

#ifndef NDEBUG
#define ASSERT(condition, message)                                             \
  do {                                                                         \
    if (!(condition)) {                                                        \
      std::stringstream ss;                                                    \
      ss << "Assertion `" #condition "` failed in " << __FILE__ << " line "    \
         << __LINE__ << ": " << message;                                       \
      DMFX::Logger::CriticalDiagnosticAt(__FILE__, __LINE__, Q_FUNC_INFO,      \
                                         "AssertionFailed", ss.str());         \
    }                                                                          \
  } while (false)
#else
#define ASSERT(condition, message)                                             \
  do {                                                                         \
    if (!(condition)) {                                                        \
      std::stringstream ss;                                                    \
      ss << "Assertion `" #condition "` failed with " << ": " << message;      \
      DMFX::Logger::CriticalDiagnosticAt(__FILE__, __LINE__, Q_FUNC_INFO,      \
                                         "AssertionFailed", ss.str());         \
    }                                                                          \
  } while (false)
#endif

#endif // DM_SUPPORT_MSGHANDLER_H
