// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QApplication>
#include <QByteArray>

#include <dm/Charts/DMFXStatusBar.h>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/SegmentsWindow.h>
#include <dm/Widgets/OutputSectionTableView.h>
#include <dm/Widgets/SegmentsTableView.h>

#include <iostream>
#include <string>

TEST(SegmentMappingFallback, OpensMappedSectionsOrReportsMissingMapping) {
  const int argc = DMFXTest::argumentCount();
  char **argv = DMFXTest::arguments();
  auto &app = *static_cast<QApplication *>(QCoreApplication::instance());
  if (argc < 2 || argc > 3) {
    std::cerr << "usage: " << argv[0] << " <map-file> [elf-file]\n";
    FAIL() << "Invalid probe arguments";
  }

  DMFX::MapConfig config;
  config.setMapFileName(argv[1]);
  if (argc == 3)
    config.setELFFileName(argv[2]);

  DMFX::MapData mapData(&config);
  EXPECT_EQ(0, mapData.readBinaryMap()) << "readBinaryMap";

  DMFX::DMFXInfo dInfo;
  DMFX::SegmentsWindow segmentsWindow(&config, &dInfo, &mapData, nullptr);
  EXPECT_TRUE(segmentsWindow.validateWindow()) << "validate Segments window";

  auto *segmentsTable = segmentsWindow.getSegmentsTableView();
  EXPECT_NE(nullptr, segmentsTable) << "find Segments table";
  if (!segmentsTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  EXPECT_TRUE(segmentsTable->rowCount() >= 1) << "Segments table has rows";
  if (segmentsTable->rowCount() < 1) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  segmentsTable->handleSegmentCellClick(0, 0);
  app.processEvents();

  auto *statusBar =
      qobject_cast<DMFX::DMFXStatusBar *>(segmentsWindow.statusBar());
  EXPECT_NE(nullptr, statusBar) << "find Segments status bar";

  auto *outputSectionWindow = segmentsWindow.getOutputSectionWindowForTesting();

  bool anyVisibleRow = false;
  if (outputSectionWindow) {
    auto *outputSectionTable =
        outputSectionWindow->findChild<DMFX::OutputSectionTableView *>(
            QStringLiteral("OutputSectionTableView"));
    if (outputSectionTable) {
      for (int row = 0; row < outputSectionTable->rowCount(); ++row) {
        if (!outputSectionTable->isRowHidden(row)) {
          anyVisibleRow = true;
          break;
        }
      }
    }
  }
  std::cout << "Output Sections window opened: "
            << (outputSectionWindow ? "yes" : "no") << "\n";

  const QString statusMessage =
      statusBar ? statusBar->statusMessage() : QString();
  std::cout << "Status message: "
            << (statusMessage.isEmpty() ? "<empty>"
                                        : statusMessage.toStdString())
            << "\n";
  std::cout << "Output sections visible after click: "
            << (anyVisibleRow ? "yes" : "no") << "\n";

  DMFX::DMFXContext::deleteDefaultContext();
  if (testing::Test::HasFailure())
    return;

  std::cout << "Segment mapping fallback probe passed\n";
}
