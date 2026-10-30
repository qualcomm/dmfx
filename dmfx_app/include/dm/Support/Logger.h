//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_SUPPORT_LOGGER_H
#define DM_SUPPORT_LOGGER_H

#include <QDebug>
#include <QString>
#include <string>
#include <vector>

namespace DMFX {

// Logging config class.
class Logger {

public:
  struct DiagnosticField {
    std::string name;
    std::string value;
  };

  Logger();
  void DebugLogger(const std::string &msg);
  void InfoLogger(const std::string &msg);
  void WarningLogger(const std::string &msg);
  void CriticalLogger(const std::string &msg);
  void CriticalDiagnostic(const std::string &code, const std::string &message,
                          const std::vector<DiagnosticField> &fields = {});
  static void
  CriticalDiagnosticAt(const char *file, int line, const char *function,
                       const std::string &code, const std::string &message,
                       const std::vector<DiagnosticField> &fields = {}) {
    QMessageLogger(file, line, function, "dmfx.critical").critical().noquote()
        << QString::fromStdString(formatDiagnostic(code, message, fields));
  }
  ~Logger() {}

private:
  static std::string
  formatDiagnostic(const std::string &code, const std::string &message,
                   const std::vector<DiagnosticField> &fields) {
    std::string formatted = "DMFX[" + code + "] " + message;
    for (const auto &field : fields)
      formatted += " | " + field.name + "=" + field.value;
    return formatted;
  }
};

} // Namespace DMFX

#endif // DM_SUPPORT_LOGGER_H
