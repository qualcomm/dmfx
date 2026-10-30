// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QAction>
#include <QApplication>
#include <QByteArray>
#include <QMetaObject>
#include <QPieSlice>
#include <QToolBar>

#include <dm/Charts/MapPieSeries.h>
#include <dm/Charts/SizeSummaryPieChartView.h>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Widgets/MapTableWidgetItem.h>
#include <dm/Widgets/OutputSectionTableView.h>

#include <iostream>
#include <string>

namespace {
QPieSlice *findSlice(DMFX::MapPieSeries *series,
                     const QString &sectionTypeName) {
  if (!series)
    return nullptr;
  for (QPieSlice *slice : series->slices()) {
    if (!slice)
      continue;
    const QString label = slice->label().section(':', 0, 0).trimmed();
    if (label == sectionTypeName)
      return slice;
  }
  return nullptr;
}

QToolBar *findSummaryToolbar(QWidget &window) {
  for (QToolBar *toolBar : window.findChildren<QToolBar *>()) {
    if (toolBar && toolBar->windowTitle() == QStringLiteral("SummaryToolBar"))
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
} // namespace

TEST(SummarySlice, OpensAndFiltersOutputSectionsByType) {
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

  DMFX::SizeSummaryPieChartView *pieChartView =
      summaryWindow.getSizeSummaryPieChartViewForTesting();
  EXPECT_NE(nullptr, pieChartView) << "get summary pie chart view";
  if (!pieChartView) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  DMFX::MapPieSeries *series = pieChartView->getSeries();
  EXPECT_NE(nullptr, series) << "get summary pie series";
  QPieSlice *codeSlice = findSlice(series, QStringLiteral("Code"));
  EXPECT_NE(nullptr, codeSlice) << "find Code slice";
  if (!series || !codeSlice) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  const bool invokeOk = QMetaObject::invokeMethod(
      series, "clicked", Qt::DirectConnection, Q_ARG(QPieSlice *, codeSlice));
  EXPECT_TRUE(invokeOk) << "invoke summary slice click";
  app.processEvents();

  DMFX::OutputSectionWindow *outputSectionWindow =
      summaryWindow.getOutputSectionWindowForTesting();
  EXPECT_NE(nullptr, outputSectionWindow)
      << "slice click launches Output Sections window";
  if (!outputSectionWindow) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  auto *outputSectionTable =
      outputSectionWindow->findChild<DMFX::OutputSectionTableView *>(
          QStringLiteral("OutputSectionTableView"));
  EXPECT_NE(nullptr, outputSectionTable) << "find Output Section table view";
  if (!outputSectionTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  int visibleRows = 0;
  int hiddenRows = 0;
  for (int row = 0; row < outputSectionTable->rowCount(); ++row) {
    if (outputSectionTable->isRowHidden(row)) {
      ++hiddenRows;
      continue;
    }

    auto *rowItem = dynamic_cast<DMFX::MapTableWidgetItem *>(
        outputSectionTable->item(row, 0));
    EXPECT_NE(nullptr, rowItem) << "visible row has map table item";
    if (!rowItem)
      continue;
    const auto *outputSection =
        mapData.getOutputSectionFromID(rowItem->getTableDataID());
    EXPECT_NE(nullptr, outputSection) << "visible row resolves output section";
    if (!outputSection)
      continue;

    const auto sectionType = mapData.getSectionType(*outputSection);
    EXPECT_EQ(DMFX::MapData::SectionType::Code, sectionType)
        << "visible row section type is Code";
    ++visibleRows;
  }

  EXPECT_TRUE(visibleRows > 0)
      << "Code slice shows at least one output section";
  EXPECT_TRUE(hiddenRows > 0) << "Code slice hides non-Code output sections";

  std::cout << "Summary slice click opened filtered Output Sections\n";
  std::cout << "Summary slice type filter: Code\n";

  QToolBar *summaryToolbar = findSummaryToolbar(summaryWindow);
  EXPECT_NE(nullptr, summaryToolbar) << "find summary toolbar";
  if (!summaryToolbar) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  QAction *outputSectionsAction =
      findAction(*summaryToolbar, QStringLiteral("OutputSectionsAction"));
  EXPECT_NE(nullptr, outputSectionsAction) << "find Output Sections action";
  if (!outputSectionsAction) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  outputSectionsAction->trigger();
  app.processEvents();

  int visibleRowsAfterToolbarLaunch = 0;
  int nonCodeVisibleRows = 0;
  for (int row = 0; row < outputSectionTable->rowCount(); ++row) {
    if (outputSectionTable->isRowHidden(row))
      continue;
    ++visibleRowsAfterToolbarLaunch;
    auto *rowItem = dynamic_cast<DMFX::MapTableWidgetItem *>(
        outputSectionTable->item(row, 0));
    if (!rowItem)
      continue;
    const auto *outputSection =
        mapData.getOutputSectionFromID(rowItem->getTableDataID());
    if (!outputSection)
      continue;
    if (mapData.getSectionType(*outputSection) != DMFX::MapData::Code)
      ++nonCodeVisibleRows;
  }

  int expectedAllOutputSectionRows = 0;
  for (const auto *outputSection : mapData.getOutputSectionVector()) {
    if (!outputSection || outputSection->output_section_size == 0)
      continue;
    ++expectedAllOutputSectionRows;
  }

  EXPECT_EQ(expectedAllOutputSectionRows, visibleRowsAfterToolbarLaunch)
      << "toolbar launch shows all output sections";
  EXPECT_TRUE(nonCodeVisibleRows > 0)
      << "toolbar launch includes non-Code output sections";
  std::cout << "Toolbar Output Sections shows all rows\n";
  std::cout << "Toolbar Output Sections visible rows: "
            << visibleRowsAfterToolbarLaunch << "\n";

  DMFX::DMFXContext::deleteDefaultContext();
  if (testing::Test::HasFailure())
    return;

  std::cout << "Summary slice probe passed\n";
}
