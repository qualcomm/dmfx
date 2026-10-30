// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#if defined(DMFX_TEST_QT_WIDGETS)
#include <QApplication>
#include <dm/Config/DMFXContext.h>
#elif defined(DMFX_TEST_QT_CORE)
#include <QCoreApplication>
#endif

namespace {

int testArgumentCount = 0;
char **testArguments = nullptr;

#if defined(DMFX_TEST_QT_WIDGETS)
class ContextCleanup : public testing::EmptyTestEventListener {
  void OnTestEnd(const testing::TestInfo &) override {
    DMFX::DMFXContext::deleteDefaultContext();
  }
};
#endif

} // namespace

int DMFXTest::argumentCount() { return testArgumentCount; }

char **DMFXTest::arguments() { return testArguments; }

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
#if defined(DMFX_TEST_QT_WIDGETS)
  if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", "offscreen");
  QApplication application(argc, argv);
  testing::UnitTest::GetInstance()->listeners().Append(new ContextCleanup);
#elif defined(DMFX_TEST_QT_CORE)
  QCoreApplication application(argc, argv);
#endif
  testArgumentCount = argc;
  testArguments = argv;
  return RUN_ALL_TESTS();
}
