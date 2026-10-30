// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QApplication>
#include <QByteArray>

#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/SegmentsWindow.h>
#include <dm/Widgets/MapTableWidgetItem.h>
#include <dm/Widgets/OutputSectionTableView.h>
#include <dm/Widgets/SegmentsTableView.h>

#include <iostream>
#include <string>

TEST(ELFOnlySegments, LoadsProgramHeadersAndOpensSections) {
  const int argc = DMFXTest::argumentCount();
  char **argv = DMFXTest::arguments();
  auto &app = *static_cast<QApplication *>(QCoreApplication::instance());
  if (argc != 2) {
    std::cerr << "usage: " << argv[0] << " <elf-file>\n";
    FAIL() << "Invalid probe arguments";
  }

  // Deliberately no map file: this exercises the ELF-only load path.
  DMFX::MapConfig config;
  config.setELFFileName(argv[1]);
  EXPECT_FALSE(config.hasMapFile()) << "no map file configured";
  EXPECT_TRUE(config.hasELFFile()) << "ELF file configured";

  DMFX::MapData mapData(&config);
  EXPECT_EQ(0, mapData.readBinaryMap()) << "readBinaryMap from ELF alone";

  DMFX::DMFXInfo dInfo;
  DMFX::SegmentsWindow segmentsWindow(&config, &dInfo, &mapData, nullptr);
  EXPECT_TRUE(segmentsWindow.validateWindow())
      << "validate Segments window from ELF alone";

  auto *segmentsTable = segmentsWindow.getSegmentsTableView();
  EXPECT_NE(nullptr, segmentsTable)
      << "Segments table is populated from ELF program headers";
  if (!segmentsTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  std::cout << "Segments row count: " << segmentsTable->rowCount() << "\n";
  EXPECT_EQ(3, segmentsTable->rowCount())
      << "Segments table has one row per ELF program header";

  int segmentZeroRow = -1;
  for (int row = 0; row < segmentsTable->rowCount(); ++row) {
    auto *nameItem =
        dynamic_cast<DMFX::MapTableWidgetItem *>(segmentsTable->item(row, 0));
    EXPECT_NE(nullptr, nameItem) << "find segment name item";
    if (!nameItem)
      continue;

    const std::string expectedName =
        "Segment " + std::to_string(nameItem->getTableDataID() + 1);
    EXPECT_EQ(expectedName, nameItem->text().toStdString())
        << "unnamed ELF-derived segment numbered label";

    if (nameItem->getTableDataID() == 0)
      segmentZeroRow = row;
  }
  std::cout << "Unnamed ELF-derived segments numbered: "
               "Segment 1,Segment 2,Segment 3\n";

  EXPECT_TRUE(segmentZeroRow >= 0) << "find segment 0 row";
  if (segmentZeroRow >= 0) {
    segmentsTable->handleSegmentCellClick(segmentZeroRow, 0);
    app.processEvents();

    auto *outputSectionWindow =
        segmentsWindow.getOutputSectionWindowForTesting();
    EXPECT_NE(nullptr, outputSectionWindow)
        << "segment click opens Output Sections window";
    if (outputSectionWindow) {
      auto *outputSectionTable =
          outputSectionWindow->findChild<DMFX::OutputSectionTableView *>(
              QStringLiteral("OutputSectionTableView"));
      bool anyVisibleRow = false;
      if (outputSectionTable) {
        for (int row = 0; row < outputSectionTable->rowCount(); ++row) {
          if (!outputSectionTable->isRowHidden(row)) {
            anyVisibleRow = true;
            break;
          }
        }
      }
      std::cout << "Output sections visible after click: "
                << (anyVisibleRow ? "yes" : "no") << "\n";
    }
  }

  DMFX::DMFXContext::deleteDefaultContext();
  if (testing::Test::HasFailure())
    return;

  std::cout << "ELF-only segments probe passed\n";
}
