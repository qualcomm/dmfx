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

namespace {
constexpr int segmentNameColumn = 0;
constexpr int outputSectionNameColumn = 0;
constexpr int outputSectionSegmentsColumn = 10;

std::string readCellText(const QTableWidget *table, int row, int column) {
  if (!table)
    return {};
  const auto *item = table->item(row, column);
  if (!item)
    return {};
  return item->text().toStdString();
}
} // namespace

TEST(SegmentsNumbered, DisplaysUnnamedSegmentsByIndex) {
  const int argc = DMFXTest::argumentCount();
  char **argv = DMFXTest::arguments();
  auto &app = *static_cast<QApplication *>(QCoreApplication::instance());
  if (argc != 2) {
    std::cerr << "usage: " << argv[0] << " <map-file>\n";
    FAIL() << "Invalid probe arguments";
  }

  DMFX::MapConfig config;
  config.setMapFileName(argv[1]);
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

  EXPECT_EQ(3, segmentsTable->rowCount()) << "Segments table row count";

  int segmentZeroRow = -1;
  for (int row = 0; row < segmentsTable->rowCount(); ++row) {
    auto *nameItem = dynamic_cast<DMFX::MapTableWidgetItem *>(
        segmentsTable->item(row, segmentNameColumn));
    EXPECT_NE(nullptr, nameItem) << "find segment name item";
    if (!nameItem)
      continue;

    const std::string expectedName =
        "Segment " + std::to_string(nameItem->getTableDataID() + 1);
    EXPECT_EQ(expectedName, nameItem->text().toStdString())
        << "unnamed segment numbered label";

    if (nameItem->getTableDataID() == 0)
      segmentZeroRow = row;
  }
  std::cout
      << "Unnamed segments table numbered: Segment 1,Segment 2,Segment 3\n";

  EXPECT_TRUE(segmentZeroRow >= 0) << "find segment 0 row";
  if (segmentZeroRow < 0) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  segmentsTable->handleSegmentCellClick(segmentZeroRow, segmentNameColumn);
  app.processEvents();

  auto *outputSectionWindow = segmentsWindow.getOutputSectionWindowForTesting();
  EXPECT_NE(nullptr, outputSectionWindow)
      << "segment click opens Output Sections window";
  if (!outputSectionWindow) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  auto *outputSectionTable =
      outputSectionWindow->findChild<DMFX::OutputSectionTableView *>(
          QStringLiteral("OutputSectionTableView"));
  EXPECT_NE(nullptr, outputSectionTable) << "find Output Sections table";
  if (!outputSectionTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  int textHotRow = -1;
  for (int row = 0; row < outputSectionTable->rowCount(); ++row) {
    if (outputSectionTable->isRowHidden(row))
      continue;
    if (readCellText(outputSectionTable, row, outputSectionNameColumn) ==
        ".text.hot") {
      textHotRow = row;
      break;
    }
  }
  EXPECT_TRUE(textHotRow >= 0) << "find visible .text.hot output section row";
  if (textHotRow >= 0) {
    const std::string segments = readCellText(outputSectionTable, textHotRow,
                                              outputSectionSegmentsColumn);
    EXPECT_EQ("Segment 1,Segment 2", segments)
        << "output section segments column numbered";
    std::cout << "Output section .text.hot segments: " << segments << "\n";
  }

  DMFX::DMFXContext::deleteDefaultContext();
  if (testing::Test::HasFailure())
    return;

  std::cout << "Segments numbered probe passed\n";
}
