// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QApplication>
#include <QByteArray>
#include <QWidget>

#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/InputAnalysisWindow.h>
#include <dm/Layout/InputSectionWindow.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/SegmentsWindow.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Layout/SymbolsWindow.h>

#include <iostream>
#include <string>

namespace {

void printOverlayStats(const char *name, QWidget &window) {
  QWidget *overlay = window.findChild<QWidget *>("DMFXLoadingOverlay");
  const int showCount = window.property("dmLoadingOverlayShownCount").toInt();
  const int hideCount = window.property("dmLoadingOverlayHiddenCount").toInt();
  const int visible =
      window.property("dmLoadingOverlayVisible").toBool() ? 1 : 0;

  std::cout << name << " overlay object="
            << (overlay ? overlay->objectName().toStdString() : "<missing>")
            << "\n";
  std::cout << name << " overlay show_count=" << showCount << "\n";
  std::cout << name << " overlay hide_count=" << hideCount << "\n";
  std::cout << name << " overlay visible=" << visible << "\n";
}

} // namespace

TEST(LoadingSpinner, CompletesLoadingAcrossViews) {
  const int argc = DMFXTest::argumentCount();
  char **argv = DMFXTest::arguments();
  auto &app = *static_cast<QApplication *>(QCoreApplication::instance());
  if (argc != 2) {
    std::cerr << "usage: loading-spinner-probe <map-file>\n";
    FAIL() << "Cannot continue this scenario";
  }

  DMFX::MapConfig config;
  config.setMapFileName(argv[1]);

  DMFX::MapData mapData(&config);
  EXPECT_EQ(0, mapData.readBinaryMap()) << "readBinaryMap";

  DMFX::DMFXInfo dInfo;
  DMFX::SummaryWindow summaryWindow(&config, &dInfo, &mapData, {}, nullptr);
  EXPECT_TRUE(summaryWindow.validateWindow()) << "validate summary window";

  summaryWindow.show();
  summaryWindow.showMaximized();
  app.processEvents();

  auto *outputSectionsWindow = summaryWindow.showOutputSectionsView();
  auto *inputSectionsWindow = summaryWindow.showInputSectionsView();
  auto *symbolsWindow = summaryWindow.showSymbolsView();
  auto *inputAnalysisWindow = summaryWindow.showInputAnalysisView();
  auto *segmentsWindow = summaryWindow.showSegmentsView();

  EXPECT_NE(nullptr, outputSectionsWindow) << "launch output sections view";
  EXPECT_NE(nullptr, inputSectionsWindow) << "launch input sections view";
  EXPECT_NE(nullptr, symbolsWindow) << "launch symbols view";
  EXPECT_NE(nullptr, inputAnalysisWindow) << "launch input analysis view";
  EXPECT_NE(nullptr, segmentsWindow) << "launch segments view";

  if (outputSectionsWindow)
    outputSectionsWindow->showSymbolsView();

  app.processEvents();

  const int summaryShowCount =
      summaryWindow.property("dmLoadingOverlayShownCount").toInt();
  const int summaryHideCount =
      summaryWindow.property("dmLoadingOverlayHiddenCount").toInt();
  EXPECT_TRUE(summaryShowCount >= 5)
      << "summary overlay show count includes summary toolbar view launches";
  EXPECT_EQ(summaryShowCount, summaryHideCount)
      << "summary overlay hide count equals show count";
  EXPECT_FALSE(summaryWindow.property("dmLoadingOverlayVisible").toBool())
      << "summary overlay hidden after view launches";

  if (outputSectionsWindow) {
    const int outputShowCount =
        outputSectionsWindow->property("dmLoadingOverlayShownCount").toInt();
    const int outputHideCount =
        outputSectionsWindow->property("dmLoadingOverlayHiddenCount").toInt();
    EXPECT_TRUE(outputShowCount >= 1)
        << "output sections overlay shown while opening symbols view";
    EXPECT_EQ(outputShowCount, outputHideCount)
        << "output sections overlay hide count equals show count";
    EXPECT_FALSE(
        outputSectionsWindow->property("dmLoadingOverlayVisible").toBool())
        << "output sections overlay hidden after child launch";
  }

  printOverlayStats("Summary", summaryWindow);
  if (outputSectionsWindow)
    printOverlayStats("OutputSections", *outputSectionsWindow);

  const std::string summaryTitle = summaryWindow.windowTitle().toStdString();
  EXPECT_EQ(std::string::npos, summaryTitle.find("[Idle]"))
      << "summary title does not contain idle state suffix";
  std::cout << "Summary title: " << summaryTitle << "\n";

  if (outputSectionsWindow) {
    const std::string outputTitle =
        outputSectionsWindow->windowTitle().toStdString();
    EXPECT_EQ(std::string::npos, outputTitle.find("[Idle]"))
        << "output sections title does not contain idle state suffix";
    std::cout << "OutputSections title: " << outputTitle << "\n";
  }

  DMFX::DMFXContext::deleteDefaultContext();

  if (testing::Test::HasFailure())
    return;

  std::cout << "Loading spinner probe passed\n";
}
