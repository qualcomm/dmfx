// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QAction>
#include <QApplication>
#include <QByteArray>
#include <QLabel>
#include <QLineEdit>
#include <QMetaObject>
#include <QPieSlice>
#include <QPushButton>
#include <QStatusBar>
#include <QToolBar>

#include <dm/Charts/MapPieSeries.h>
#include <dm/Charts/SizeSummaryPieChartView.h>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/InputAnalysisWindow.h>
#include <dm/Layout/InputSectionWindow.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/SearchGridLayout.h>
#include <dm/Layout/SearchWindow.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Layout/SymbolsWindow.h>
#include <dm/Widgets/InputSectionsTableView.h>
#include <dm/Widgets/MapTableView.h>

#include <iostream>
#include <string>

namespace {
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

QPieSlice *findCodeSlice(DMFX::MapPieSeries *series) {
  if (!series)
    return nullptr;
  for (QPieSlice *slice : series->slices()) {
    if (slice &&
        slice->label().section(':', 0, 0).trimmed() == QStringLiteral("Code"))
      return slice;
  }
  return nullptr;
}

size_t visibleRows(const DMFX::MapTableView *table) {
  if (!table)
    return 0;
  size_t rows = 0;
  for (int row = 0; row < table->rowCount(); ++row) {
    if (!table->isRowHidden(row))
      ++rows;
  }
  return rows;
}

template <typename Window>
void expectOutputSectionsNotice(Window &window, const char *actionName) {
  SCOPED_TRACE(actionName);
  auto *action =
      window.template findChild<QAction *>(QString::fromLatin1(actionName));
  ASSERT_NE(nullptr, action) << "find Output Sections action";
  window.show();
  action->trigger();

  EXPECT_EQ(nullptr, window.getOutputSectionWindowForTesting())
      << "empty Output Sections view is not opened";
  const QString message =
      QStringLiteral("The Output Sections view has no data to show.");
  const auto *notification = window.template findChild<QLabel *>(
      QStringLiteral("DMFXEmptyViewNotification"));
  ASSERT_NE(nullptr, notification) << "find notification";
  EXPECT_TRUE(notification->isVisible()) << "notification is shown";
  EXPECT_EQ(message, notification->text()) << "notification text";
  const auto *statusLabel = window.statusBar()->template findChild<QLabel *>(
      QStringLiteral("DMFXStatusMessageLabel"));
  ASSERT_NE(nullptr, statusLabel) << "find status bar message";
  EXPECT_TRUE(statusLabel->isVisible()) << "status bar message is shown";
  EXPECT_EQ(message, statusLabel->text()) << "status bar text";
  std::cout << actionName << " reported an empty view\n";
}
} // namespace

TEST(RelocatableInputs, SupportsSummaryAndDrilldownsWithoutOutputSections) {
  const int argc = DMFXTest::argumentCount();
  char **argv = DMFXTest::arguments();
  auto &app = *static_cast<QApplication *>(QCoreApplication::instance());
  if (argc != 3 || (std::string(argv[1]) != "--elf" &&
                    std::string(argv[1]) != "--archive")) {
    std::cerr << "usage: " << argv[0] << " <--elf|--archive> <path>\n";
    FAIL() << "Invalid probe arguments";
  }

  const bool archiveInput = std::string(argv[1]) == "--archive";
  DMFX::MapConfig config;
  if (archiveInput)
    config.setArchiveFileName(argv[2]);
  else
    config.setELFFileName(argv[2]);

  DMFX::MapData mapData(&config);
  EXPECT_EQ(0, mapData.readBinaryMap()) << "read relocatable input";
  EXPECT_EQ(0, mapData.getOutputSectionVector().size())
      << "output section vector is empty";
  EXPECT_FALSE(mapData.getInputSectionVector().empty())
      << "input sections are populated";
  EXPECT_FALSE(mapData.getInputAnalysisInputSectionVector().empty())
      << "input analysis sections are populated";
  EXPECT_EQ(0, mapData.getInputAnalysisOutputSectionVector().size())
      << "input analysis output sections are empty";

  for (const auto &section : mapData.getInputSectionVector()) {
    EXPECT_TRUE(section.output_section_id >=
                mapData.getOutputSectionVector().size())
        << "input section has no output section owner";
  }

  DMFX::DMFXInfo dInfo;
  DMFX::SummaryWindow summaryWindow(&config, &dInfo, &mapData, {}, nullptr);
  EXPECT_TRUE(summaryWindow.validateWindow()) << "validate summary window";

  QToolBar *toolbar = findSummaryToolbar(summaryWindow);
  EXPECT_NE(nullptr, toolbar) << "find summary toolbar";
  if (toolbar) {
    EXPECT_EQ(nullptr,
              findAction(*toolbar, QStringLiteral("OutputSectionsAction")))
        << "summary has no Output Sections action";
  }

  auto *pieChart = summaryWindow.getSizeSummaryPieChartViewForTesting();
  EXPECT_NE(nullptr, pieChart) << "get summary pie chart";
  DMFX::MapPieSeries *series = pieChart ? pieChart->getSeries() : nullptr;
  QPieSlice *codeSlice = findCodeSlice(series);
  EXPECT_NE(nullptr, codeSlice) << "find Code slice from input sections";
  if (series && codeSlice) {
    const bool invoked = QMetaObject::invokeMethod(
        series, "clicked", Qt::DirectConnection, Q_ARG(QPieSlice *, codeSlice));
    EXPECT_TRUE(invoked) << "invoke Code slice click";
    app.processEvents();
  }

  EXPECT_EQ(nullptr, summaryWindow.getOutputSectionWindowForTesting())
      << "summary slice does not open Output Sections";
  auto *inputSectionWindow = summaryWindow.getInputSectionWindowForTesting();
  EXPECT_NE(nullptr, inputSectionWindow)
      << "summary slice opens Input Sections";
  if (inputSectionWindow) {
    auto *inputTable = inputSectionWindow->getInputSectionsTableView();
    EXPECT_NE(nullptr, inputTable) << "find filtered Input Sections table";
    EXPECT_TRUE(visibleRows(inputTable) > 0)
        << "Code slice shows relocatable input sections";
  }

  auto *searchWindow =
      summaryWindow.showSearchView(QStringLiteral(".text"), false);
  EXPECT_NE(nullptr, searchWindow) << "open Search view";
  if (searchWindow) {
    auto *searchGrid = searchWindow->getSearchGridLayoutForTesting();
    EXPECT_NE(nullptr, searchGrid) << "get Search grid";
    if (searchGrid) {
      auto *inputTable = searchGrid->getInputSectionsTableView();
      auto *outputTable = searchGrid->getOutputSectionsTableView();
      EXPECT_TRUE(visibleRows(inputTable) > 0)
          << "search finds relocatable input sections";
      EXPECT_EQ(0, outputTable ? outputTable->rowCount() : 0)
          << "search Output Sections table is empty";
    }
  }

  auto *inputAnalysisWindow = summaryWindow.showInputAnalysisView();
  EXPECT_NE(nullptr, inputAnalysisWindow) << "open Input Analysis view";
  if (inputAnalysisWindow) {
    EXPECT_TRUE(inputAnalysisWindow->validateWindow())
        << "validate Input Analysis view";
    EXPECT_FALSE(
        inputAnalysisWindow->dumpInputTreeForTesting().trimmed().isEmpty())
        << "input analysis tree is populated";
  }

  DMFX::DMFXContext::deleteDefaultContext();
  if (testing::Test::HasFailure())
    return;

  std::cout
      << "Relocatable input routes sections only through Input Sections\n";
  std::cout << "Relocatable input probe passed\n";
}

TEST(RelocatableInputs, ReportsEmptyOutputSectionsFromToolbars) {
  const int argc = DMFXTest::argumentCount();
  char **argv = DMFXTest::arguments();
  if (argc != 3 || (std::string(argv[1]) != "--elf" &&
                    std::string(argv[1]) != "--archive"))
    FAIL() << "usage: " << argv[0] << " <--elf|--archive> <path>";

  DMFX::MapConfig config;
  if (std::string(argv[1]) == "--archive")
    config.setArchiveFileName(argv[2]);
  else
    config.setELFFileName(argv[2]);
  DMFX::MapData mapData(&config);
  ASSERT_EQ(0, mapData.readBinaryMap()) << "read relocatable input";
  ASSERT_FALSE(mapData.hasOutputSections());

  DMFX::DMFXInfo dInfo;
  DMFX::InputAnalysisWindow inputAnalysis(&config, &dInfo, &mapData, nullptr);
  expectOutputSectionsNotice(inputAnalysis,
                             "InputAnalysisOutputSectionsAction");
  DMFX::SymbolsWindow symbols(&config, &dInfo, &mapData, nullptr);
  expectOutputSectionsNotice(symbols, "SymbolsOutputSectionsAction");
  DMFX::InputSectionWindow inputSections(&config, &dInfo, &mapData, nullptr);
  expectOutputSectionsNotice(inputSections,
                             "InputSectionsOutputSectionsAction");
}
