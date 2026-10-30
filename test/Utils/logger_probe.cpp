//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include "gtest_support.h"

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

} // namespace

class Logger : public testing::Test {
protected:
  void SetUp() override {
    capturedMessages.clear();
    QLoggingCategory::setFilterRules(QStringLiteral(
        "dmfx.debug.debug=true\ndmfx.info.info=true\n"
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

    ASSERT_EQ(verboseCount + 3, capturedMessages.size());
  }

  const std::size_t verboseCount = DMFX_RELEASE_BUILD ? 0 : 3;
};

TEST_F(Logger, BuildSpecificSeveritiesAndSourceContext) {
  const QtMsgType verboseTypes[] = {QtDebugMsg, QtInfoMsg, QtWarningMsg};
  const std::string verboseCategories[] = {"dmfx.debug", "dmfx.info",
                                           "dmfx.warning"};
  const std::string verboseMessages[] = {
      "logger-debug-message", "logger-info-message", "logger-warning-message"};
  for (std::size_t index = 0; index < verboseCount; ++index) {
    const auto &diagnostic = capturedMessages[index];
    EXPECT_EQ(verboseTypes[index], diagnostic.type)
        << "expected verbose severity";
    EXPECT_EQ(verboseCategories[index], diagnostic.category)
        << "expected verbose category";
    EXPECT_EQ(verboseMessages[index], diagnostic.message)
        << "expected verbose message";
    EXPECT_TRUE(!diagnostic.file.empty() && diagnostic.line > 0)
        << "expected Qt source context for verbose message";
  }

  const auto &plainCritical = capturedMessages[verboseCount];
  EXPECT_EQ(QtCriticalMsg, plainCritical.type)
      << "expected plain critical severity";
  EXPECT_EQ("dmfx.critical", plainCritical.category)
      << "expected plain critical category";
  EXPECT_EQ("logger-critical-message", plainCritical.message)
      << "expected plain critical message";
}

TEST_F(Logger, StructuredCriticalDiagnostic) {
  const auto &critical = capturedMessages[verboseCount + 1];
  EXPECT_EQ(QtCriticalMsg, critical.type) << "expected critical severity";
  EXPECT_EQ("dmfx.critical", critical.category) << "expected critical category";
  EXPECT_EQ("DMFX[InputFileNotFound] Input file was not found. | "
            "option=--map-file | path=missing.map.bin",
            critical.message)
      << "expected structured diagnostic message";
  EXPECT_TRUE(!critical.file.empty() && critical.line > 0)
      << "expected Qt source context for critical message";
}

TEST_F(Logger, AssertionDiagnostic) {
  const auto &assertion = capturedMessages[verboseCount + 2];
  EXPECT_EQ(QtCriticalMsg, assertion.type)
      << "expected assertion critical severity";
  EXPECT_EQ("dmfx.critical", assertion.category)
      << "expected assertion critical category";
  EXPECT_EQ(0, assertion.message.find("DMFX[AssertionFailed]"))
      << "expected structured assertion diagnostic";
  EXPECT_NE(std::string::npos,
            assertion.message.find("logger-assertion-message"))
      << "expected assertion message";
  EXPECT_TRUE(!assertion.file.empty() && assertion.line > 0)
      << "expected Qt source context for assertion message";

  ASSERT_FALSE(HasFailure());
  std::cout << "Logger probe passed\n";
}
