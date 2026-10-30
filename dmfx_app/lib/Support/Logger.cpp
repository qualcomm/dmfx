//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QDebug>
#include <QString>
#include <dm/Support/Logger.h>
#include <dm/Support/LoggingCategories.h>

using namespace DMFX;

Logger::Logger() {}

void Logger::DebugLogger(const std::string &msg) {
  if (DMFX_RELEASE_BUILD)
    return;

  QMessageLogger(__FILE__, __LINE__, Q_FUNC_INFO, logDebug().categoryName())
          .debug(logDebug())
          .noquote()
      << QString::fromStdString(msg);
}

void Logger::InfoLogger(const std::string &msg) {
  if (DMFX_RELEASE_BUILD)
    return;

  QMessageLogger(__FILE__, __LINE__, Q_FUNC_INFO, logInfo().categoryName())
          .info(logInfo())
          .noquote()
      << QString::fromStdString(msg);
}

void Logger::WarningLogger(const std::string &msg) {
  if (DMFX_RELEASE_BUILD)
    return;

  QMessageLogger(__FILE__, __LINE__, Q_FUNC_INFO, logWarning().categoryName())
          .warning(logWarning())
          .noquote()
      << QString::fromStdString(msg);
}

void Logger::CriticalLogger(const std::string &msg) {
  QMessageLogger(__FILE__, __LINE__, Q_FUNC_INFO, logCritical().categoryName())
          .critical(logCritical())
          .noquote()
      << QString::fromStdString(msg);
}

void Logger::CriticalDiagnostic(const std::string &code,
                                const std::string &message,
                                const std::vector<DiagnosticField> &fields) {
  CriticalDiagnosticAt(__FILE__, __LINE__, Q_FUNC_INFO, code, message, fields);
}
