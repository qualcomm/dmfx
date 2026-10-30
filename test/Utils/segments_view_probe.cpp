// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QAction>
#include <QApplication>
#include <QByteArray>
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QToolBar>
#include <QToolButton>

#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/SearchGridLayout.h>
#include <dm/Layout/SearchWindow.h>
#include <dm/Layout/SegmentsWindow.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Widgets/MapTableView.h>
#include <dm/Widgets/MapTableWidgetItem.h>
#include <dm/Widgets/OutputSectionTableView.h>
#include <dm/Widgets/SegmentsTableView.h>

#include <iostream>
#include <limits>
#include <string>
#include <unordered_set>

namespace {
using DMFX::MapDataTypes;

QToolBar *findSummaryToolbar(QWidget &window) {
  for (QToolBar *toolBar : window.findChildren<QToolBar *>()) {
    if (toolBar && toolBar->windowTitle() == QStringLiteral("SummaryToolBar"))
      return toolBar;
  }
  return nullptr;
}

QToolBar *findSegmentsToolbar(QWidget &window) {
  for (QToolBar *toolBar : window.findChildren<QToolBar *>()) {
    if (toolBar && toolBar->windowTitle() == QStringLiteral("SegmentsToolBar"))
      return toolBar;
  }
  return nullptr;
}

QAction *findAction(QToolBar &toolBar, const QString &objectName) {
  for (QAction *action : toolBar.actions()) {
    if (action && action->objectName() == objectName)
      return action;
  }
  return nullptr;
}

std::unordered_set<MapDataTypes::OutputSectionIDType>
collectAllRenderableOutputSections(const DMFX::MapData &mapData) {
  std::unordered_set<MapDataTypes::OutputSectionIDType> ids;
  const auto &outputSections = mapData.getOutputSectionVector();
  for (size_t index = 0; index < outputSections.size(); ++index) {
    const auto *outputSection = outputSections[index];
    if (!outputSection || outputSection->output_section_size == 0)
      continue;
    ids.insert(static_cast<MapDataTypes::OutputSectionIDType>(index));
  }
  return ids;
}

std::unordered_set<MapDataTypes::OutputSectionIDType>
collectRenderableOutputSectionsForSegment(
    const DMFX::MapData &mapData, MapDataTypes::SegmentIDType segmentID) {
  std::unordered_set<MapDataTypes::OutputSectionIDType> ids;
  const auto *segment = mapData.getSegmentFromID(segmentID);
  if (!segment)
    return ids;

  for (uint32_t outputSectionID : segment->output_section_id) {
    const auto typedID =
        static_cast<MapDataTypes::OutputSectionIDType>(outputSectionID);
    const auto *outputSection = mapData.getOutputSectionFromID(typedID);
    if (!outputSection || outputSection->output_section_size == 0)
      continue;
    ids.insert(typedID);
  }
  return ids;
}

bool chooseSegmentForFiltering(
    const DMFX::MapData &mapData, MapDataTypes::SegmentIDType *segmentID,
    std::unordered_set<MapDataTypes::OutputSectionIDType> *expectedIDs) {
  if (!segmentID || !expectedIDs)
    return false;

  const auto allRenderable = collectAllRenderableOutputSections(mapData);
  const auto &segments = mapData.getSegmentVector();
  if (segments.empty())
    return false;

  bool foundSegment = false;
  MapDataTypes::SegmentIDType selectedID = 0;
  size_t selectedCount = std::numeric_limits<size_t>::max();

  for (size_t index = 0; index < segments.size(); ++index) {
    const auto currentID = static_cast<MapDataTypes::SegmentIDType>(index);
    const auto currentIDs =
        collectRenderableOutputSectionsForSegment(mapData, currentID);
    if (currentIDs.empty())
      continue;

    const size_t currentCount = currentIDs.size();
    const bool strictSubset = currentCount < allRenderable.size();
    if (!foundSegment || (strictSubset && currentCount < selectedCount) ||
        (strictSubset && selectedCount == allRenderable.size() &&
         currentCount <= selectedCount)) {
      foundSegment = true;
      selectedID = currentID;
      selectedCount = currentCount;
      *expectedIDs = currentIDs;
      if (strictSubset && currentCount == 1)
        break;
    }
  }

  if (!foundSegment)
    return false;

  *segmentID = selectedID;
  return true;
}

int findSegmentRowByID(DMFX::SegmentsTableView &table,
                       MapDataTypes::SegmentIDType segmentID) {
  for (int row = 0; row < table.rowCount(); ++row) {
    auto *rowItem =
        dynamic_cast<DMFX::MapTableWidgetItem *>(table.item(row, 0));
    if (!rowItem)
      continue;
    if (rowItem->getTableDataID() == segmentID)
      return row;
  }
  return -1;
}

std::unordered_set<MapDataTypes::OutputSectionIDType>
collectVisibleOutputSectionIDs(DMFX::OutputSectionTableView &table) {
  std::unordered_set<MapDataTypes::OutputSectionIDType> ids;
  for (int row = 0; row < table.rowCount(); ++row) {
    if (table.isRowHidden(row))
      continue;
    auto *rowItem =
        dynamic_cast<DMFX::MapTableWidgetItem *>(table.item(row, 0));
    if (!rowItem)
      continue;
    ids.insert(rowItem->getTableDataID());
  }
  return ids;
}

} // namespace

TEST(SegmentsView, OpensAndFiltersMappedOutputSections) {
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
  DMFX::SummaryWindow summaryWindow(&config, &dInfo, &mapData, {}, nullptr);
  EXPECT_TRUE(summaryWindow.validateWindow()) << "validate summary window";

  QToolBar *summaryToolbar = findSummaryToolbar(summaryWindow);
  EXPECT_NE(nullptr, summaryToolbar) << "find summary toolbar";
  if (!summaryToolbar)
    FAIL() << "Cannot continue this scenario";

  QAction *segmentsAction =
      findAction(*summaryToolbar, QStringLiteral("SegmentsAction"));
  EXPECT_NE(nullptr, segmentsAction) << "find Segments action";
  if (!segmentsAction)
    FAIL() << "Cannot continue this scenario";

  std::cout << "Summary Segments toolbar action found\n";
  segmentsAction->trigger();
  app.processEvents();

  DMFX::SegmentsWindow *segmentsWindow =
      summaryWindow.getSegmentsWindowForTesting();
  EXPECT_NE(nullptr, segmentsWindow) << "launch Segments window";
  if (!segmentsWindow)
    FAIL() << "Cannot continue this scenario";
  EXPECT_TRUE(segmentsWindow->validateWindow()) << "validate Segments window";
  std::cout << "Segments action launched\n";

  QToolBar *segmentsToolbar = findSegmentsToolbar(*segmentsWindow);
  EXPECT_NE(nullptr, segmentsToolbar) << "find Segments toolbar";
  EXPECT_TRUE(segmentsToolbar &&
              segmentsToolbar->findChild<QToolButton *>(
                  QStringLiteral("ColumnsToolButton")) != nullptr)
      << "find Segments Columns button";
  if (!segmentsToolbar)
    FAIL() << "Cannot continue this scenario";

  auto *segmentsSearchInput = segmentsToolbar->findChild<QLineEdit *>(
      QStringLiteral("SegmentsSearchInput"));
  auto *segmentsRegexCheckBox = segmentsToolbar->findChild<QCheckBox *>(
      QStringLiteral("SegmentsRegexCheckbox"));
  auto *segmentsSearchButton = segmentsToolbar->findChild<QPushButton *>(
      QStringLiteral("SegmentsSearchButton"));
  EXPECT_NE(nullptr, segmentsSearchInput) << "find Segments search input";
  EXPECT_NE(nullptr, segmentsRegexCheckBox)
      << "find Segments wildcard checkbox";
  EXPECT_TRUE(segmentsRegexCheckBox &&
              segmentsRegexCheckBox->text() == QStringLiteral("Wildcard"))
      << "Segments wildcard checkbox label";
  EXPECT_NE(nullptr, segmentsSearchButton) << "find Segments search button";
  if (!segmentsSearchInput || !segmentsRegexCheckBox || !segmentsSearchButton)
    FAIL() << "Cannot continue this scenario";
  std::cout << "Segments toolbar search controls found\n";

  segmentsSearchInput->setText(QStringLiteral("MAIN"));
  segmentsRegexCheckBox->setChecked(false);
  segmentsSearchButton->click();
  app.processEvents();

  DMFX::SearchWindow *searchWindow =
      segmentsWindow->getSearchWindowForTesting();
  EXPECT_NE(nullptr, searchWindow) << "Segments search opens SearchWindow";
  if (!searchWindow)
    FAIL() << "Cannot continue this scenario";
  std::cout << "Segments toolbar search launched\n";

  segmentsSearchInput->setText(QStringLiteral("*"));
  segmentsRegexCheckBox->setChecked(true);
  segmentsSearchButton->click();
  app.processEvents();
  DMFX::SearchGridLayout *searchGrid =
      searchWindow->getSearchGridLayoutForTesting();
  DMFX::MapTableView *searchSegmentsTable =
      searchGrid ? searchGrid->getSegmentsTableView() : nullptr;
  bool wildcardRowVisible = false;
  if (searchSegmentsTable) {
    for (int row = 0; row < searchSegmentsTable->rowCount(); ++row) {
      if (!searchSegmentsTable->isRowHidden(row)) {
        wildcardRowVisible = true;
        break;
      }
    }
  }
  EXPECT_TRUE(wildcardRowVisible)
      << "Segments wildcard search keeps matching rows visible";
  if (wildcardRowVisible)
    std::cout << "Segments toolbar wildcard search verified\n";

  DMFX::SegmentsTableView *segmentsTable =
      segmentsWindow->getSegmentsTableView();
  EXPECT_NE(nullptr, segmentsTable) << "find Segments table";
  if (!segmentsTable)
    FAIL() << "Cannot continue this scenario";
  const QString fileSizeHeader = segmentsTable->horizontalHeaderItem(6)->text();
  const QString memorySizeHeader =
      segmentsTable->horizontalHeaderItem(7)->text();
  EXPECT_TRUE(fileSizeHeader.startsWith(QStringLiteral("File Size (")) &&
              fileSizeHeader.endsWith(QLatin1Char(')')))
      << "segment file size header";
  EXPECT_TRUE(memorySizeHeader.startsWith(QStringLiteral("Memory Size (")) &&
              memorySizeHeader.endsWith(QLatin1Char(')')))
      << "segment memory size header";
  EXPECT_EQ(memorySizeHeader.mid(memorySizeHeader.indexOf(QLatin1Char('('))),
            fileSizeHeader.mid(fileSizeHeader.indexOf(QLatin1Char('('))))
      << "segment size columns share a unit";
  if (segmentsTable->rowCount() > 0) {
    EXPECT_TRUE(segmentsTable->item(0, 6)->toolTip().endsWith(" Bytes"))
        << "segment file size exact-byte tooltip";
    EXPECT_TRUE(segmentsTable->item(0, 7)->toolTip().endsWith(" Bytes"))
        << "segment memory size exact-byte tooltip";
  }

  MapDataTypes::SegmentIDType selectedSegmentID = 0;
  std::unordered_set<MapDataTypes::OutputSectionIDType> expectedOutputIDs;
  EXPECT_TRUE(chooseSegmentForFiltering(mapData, &selectedSegmentID,
                                        &expectedOutputIDs))
      << "choose segment with mapped output sections";
  if (expectedOutputIDs.empty())
    FAIL() << "Cannot continue this scenario";

  const int segmentRow = findSegmentRowByID(*segmentsTable, selectedSegmentID);
  EXPECT_TRUE(segmentRow >= 0) << "find selected segment row";
  if (segmentRow < 0)
    FAIL() << "Cannot continue this scenario";

  segmentsTable->handleSegmentCellClick(segmentRow, 0);
  app.processEvents();

  DMFX::OutputSectionWindow *outputSectionWindow =
      segmentsWindow->getOutputSectionWindowForTesting();
  EXPECT_NE(nullptr, outputSectionWindow)
      << "segment click launches Output Sections window";
  if (!outputSectionWindow)
    FAIL() << "Cannot continue this scenario";

  auto *outputSectionTable =
      outputSectionWindow->findChild<DMFX::OutputSectionTableView *>(
          QStringLiteral("OutputSectionTableView"));
  EXPECT_NE(nullptr, outputSectionTable) << "find Output Sections table";
  if (!outputSectionTable)
    FAIL() << "Cannot continue this scenario";

  const auto actualVisibleIDs =
      collectVisibleOutputSectionIDs(*outputSectionTable);
  EXPECT_EQ(expectedOutputIDs, actualVisibleIDs)
      << "segment filter output section IDs";

  std::cout << "Segment click opened filtered Output Sections\n";
  std::cout << "Filtered segment id: " << selectedSegmentID << "\n";
  std::cout << "Filtered output section count: " << actualVisibleIDs.size()
            << "\n";

  DMFX::DMFXContext::deleteDefaultContext();
  if (testing::Test::HasFailure())
    return;

  std::cout << "Segments view probe passed\n";
}
