//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#include <QCoreApplication>
#include <QLoggingCategory>
#include <QString>
#include <dm/Support/Logger.h>
#include <dm/Support/MsgHandler.h>
#include <iostream>
#include <string>
#include <vector>

namespace {

struct CapturedMessage {
  QtMsgType type;
  std::string category;
  std::string message;
  std::string file;
  int line;
};

std::vector<CapturedMessage> capturedMessages;

void captureMessage(QtMsgType type, const QMessageLogContext &context,
                    const QString &message) {
  capturedMessages.push_back({type, context.category ? context.category : "",
                              message.toStdString(),
                              context.file ? context.file : "", context.line});
}

bool expect(bool condition, const char *message) {
  if (condition)
    return true;
  std::cerr << "logger probe failed: " << message << "\n";
  return false;
}

} // namespace

int main(int argc, char **argv) {
  QCoreApplication application(argc, argv);
  QLoggingCategory::setFilterRules(
      QStringLiteral("dmfx.debug.debug=true\ndmfx.info.info=true\n"
                     "dmfx.warning.warning=true\ndmfx.critical.critical=true"));
  QtMessageHandler previousHandler = qInstallMessageHandler(captureMessage);

  DMFX::Logger logger;
  logger.DebugLogger("logger-debug-message");
  logger.InfoLogger("logger-info-message");
  logger.WarningLogger("logger-warning-message");
  logger.CriticalLogger("logger-critical-message");
  logger.CriticalDiagnostic(
      "InputFileNotFound", "Input file was not found.",
      {{"option", "--map-file"}, {"path", "missing.map.bin"}});
  ASSERT(false, "logger-assertion-message");

  qInstallMessageHandler(previousHandler);

  const std::size_t verboseCount = DMFX_RELEASE_BUILD ? 0 : 3;
  const std::size_t expectedCount = verboseCount + 3;
  bool valid = expect(capturedMessages.size() == expectedCount,
                      "expected build-mode-specific Qt diagnostics");
  if (capturedMessages.size() != expectedCount)
    return 1;

  const QtMsgType verboseTypes[] = {QtDebugMsg, QtInfoMsg, QtWarningMsg};
  const std::string verboseCategories[] = {"dmfx.debug", "dmfx.info",
                                           "dmfx.warning"};
  const std::string verboseMessages[] = {
      "logger-debug-message", "logger-info-message", "logger-warning-message"};
  for (std::size_t index = 0; index < verboseCount; ++index) {
    const auto &diagnostic = capturedMessages[index];
    valid &= expect(diagnostic.type == verboseTypes[index],
                    "expected verbose severity");
    valid &= expect(diagnostic.category == verboseCategories[index],
                    "expected verbose category");
    valid &= expect(diagnostic.message == verboseMessages[index],
                    "expected verbose message");
    valid &= expect(!diagnostic.file.empty() && diagnostic.line > 0,
                    "expected Qt source context for verbose message");
  }

  const auto &plainCritical = capturedMessages[verboseCount];
  valid &= expect(plainCritical.type == QtCriticalMsg,
                  "expected plain critical severity");
  valid &= expect(plainCritical.category == "dmfx.critical",
                  "expected plain critical category");
  valid &= expect(plainCritical.message == "logger-critical-message",
                  "expected plain critical message");

  const auto &critical = capturedMessages[verboseCount + 1];
  valid &= expect(critical.type == QtCriticalMsg, "expected critical severity");
  valid &= expect(critical.category == "dmfx.critical",
                  "expected critical category");
  valid &= expect(critical.message ==
                      "DMFX[InputFileNotFound] Input file was not found. | "
                      "option=--map-file | path=missing.map.bin",
                  "expected structured diagnostic message");
  valid &= expect(!critical.file.empty() && critical.line > 0,
                  "expected Qt source context for critical message");

  const auto &assertion = capturedMessages[verboseCount + 2];
  valid &= expect(assertion.type == QtCriticalMsg,
                  "expected assertion critical severity");
  valid &= expect(assertion.category == "dmfx.critical",
                  "expected assertion critical category");
  valid &= expect(assertion.message.find("DMFX[AssertionFailed]") == 0,
                  "expected structured assertion diagnostic");
  valid &= expect(assertion.message.find("logger-assertion-message") !=
                      std::string::npos,
                  "expected assertion message");
  valid &= expect(!assertion.file.empty() && assertion.line > 0,
                  "expected Qt source context for assertion message");

  if (!valid)
    return 1;

  std::cout << "Logger probe passed\n";
  return 0;
}
