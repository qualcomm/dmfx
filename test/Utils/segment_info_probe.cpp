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
#include <dm/Widgets/OutputSectionTableView.h>
#include <dm/Widgets/SegmentsTableView.h>

#include <algorithm>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {
constexpr int segmentNameColumn = 0;
constexpr int segmentTypeColumn = 1;
constexpr int outputSectionsColumn = 9;
constexpr int outputSectionSegmentsColumn = 10;

std::string readCellText(const QTableWidget *table, int row, int column) {
  if (!table)
    return {};
  const auto *item = table->item(row, column);
  if (!item)
    return {};
  return item->text().toStdString();
}

int findRowBySegmentName(const QTableWidget *table, const std::string &name) {
  if (!table)
    return -1;
  for (int row = 0; row < table->rowCount(); ++row) {
    if (readCellText(table, row, segmentNameColumn) == name)
      return row;
  }
  return -1;
}

std::vector<std::string>
collectVisibleOutputSectionNames(const DMFX::OutputSectionTableView *table) {
  std::vector<std::string> names;
  if (!table)
    return names;
  for (int row = 0; row < table->rowCount(); ++row) {
    if (table->isRowHidden(row))
      continue;
    const std::string name = readCellText(table, row, 0);
    if (!name.empty())
      names.push_back(name);
  }
  std::sort(names.begin(), names.end());
  return names;
}
} // namespace

TEST(SegmentInfo, DisplaysHeaderAndMappedSectionDetails) {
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

  const int rowA = findRowBySegmentName(segmentsTable, "A");
  const int rowB = findRowBySegmentName(segmentsTable, "B");
  EXPECT_TRUE(rowA >= 0) << "find segment A row";
  EXPECT_TRUE(rowB >= 0) << "find segment B row";
  if (rowA < 0 || rowB < 0) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  const std::string typeA =
      readCellText(segmentsTable, rowA, segmentTypeColumn);
  const std::string typeB =
      readCellText(segmentsTable, rowB, segmentTypeColumn);
  EXPECT_EQ("LOAD", typeA) << "segment A type";
  EXPECT_EQ("DYNAMIC", typeB) << "segment B type";

  const std::string outputSectionsA =
      readCellText(segmentsTable, rowA, outputSectionsColumn);
  const std::string outputSectionsB =
      readCellText(segmentsTable, rowB, outputSectionsColumn);
  EXPECT_NE(std::string::npos, outputSectionsA.find(".dynamic"))
      << "segment A contains .dynamic";
  EXPECT_NE(std::string::npos, outputSectionsB.find(".dynamic"))
      << "segment B contains .dynamic";

  std::cout << "Segments table contains: A,B\n";
  std::cout << "Segment A type: " << typeA << "\n";
  std::cout << "Segment B type: " << typeB << "\n";

  segmentsTable->handleSegmentCellClick(rowB, segmentNameColumn);
  app.processEvents();

  auto *outputSectionWindow = segmentsWindow.getOutputSectionWindowForTesting();
  EXPECT_NE(nullptr, outputSectionWindow)
      << "segment B click opens Output Sections window";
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

  EXPECT_EQ(11, outputSectionTable->columnCount())
      << "Output Sections column count includes Segments";
  const auto *segmentsHeader =
      outputSectionTable->horizontalHeaderItem(outputSectionSegmentsColumn);
  EXPECT_EQ("Segments",
            segmentsHeader ? segmentsHeader->text().toStdString() : "")
      << "Output Sections Segments header";

  int dynamicOutputSectionRow = -1;
  for (int row = 0; row < outputSectionTable->rowCount(); ++row) {
    if (readCellText(outputSectionTable, row, 0) == ".dynamic") {
      dynamicOutputSectionRow = row;
      break;
    }
  }
  EXPECT_TRUE(dynamicOutputSectionRow >= 0)
      << "find dynamic output section row";
  const std::string dynamicOutputSectionSegments =
      dynamicOutputSectionRow >= 0
          ? readCellText(outputSectionTable, dynamicOutputSectionRow,
                         outputSectionSegmentsColumn)
          : std::string();
  EXPECT_EQ("A,B", dynamicOutputSectionSegments)
      << "dynamic output section segments";

  const auto visibleOutputSections =
      collectVisibleOutputSectionNames(outputSectionTable);
  EXPECT_EQ(1, visibleOutputSections.size())
      << "segment B filter produces one output section";
  EXPECT_EQ(".dynamic", visibleOutputSections.empty()
                            ? std::string()
                            : visibleOutputSections.front())
      << "segment B filtered output section";

  if (!visibleOutputSections.empty())
    std::cout << "Segment B click filtered output sections: "
              << visibleOutputSections.front() << "\n";
  std::cout << "Dynamic output section segments: "
            << dynamicOutputSectionSegments << "\n";

  DMFX::DMFXContext::deleteDefaultContext();
  if (testing::Test::HasFailure())
    return;

  std::cout << "Segment info probe passed\n";
}
