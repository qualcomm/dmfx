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
#include <QWidget>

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
#include <dm/Widgets/MapTableView.h>

#include <functional>
#include <iostream>
#include <string>

namespace {
QToolBar *findToolBar(QWidget &window, const QString &title) {
  for (QToolBar *toolBar : window.findChildren<QToolBar *>()) {
    if (toolBar && toolBar->windowTitle() == title)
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

bool hasActionText(QToolBar &toolBar, const QString &text) {
  for (QAction *action : toolBar.actions()) {
    if (action && action->text() == text)
      return true;
  }
  return false;
}

bool hasVisibleRows(DMFX::MapTableView *table) {
  if (!table)
    return false;
  for (int row = 0; row < table->rowCount(); ++row) {
    if (!table->isRowHidden(row))
      return true;
  }
  return false;
}

bool searchHasVisibleRows(DMFX::SearchWindow *window) {
  if (!window)
    return false;
  DMFX::SearchGridLayout *layout = window->getSearchGridLayoutForTesting();
  return layout && (hasVisibleRows(layout->getSymbolsTableView()) ||
                    hasVisibleRows(layout->getInputSectionsTableView()) ||
                    hasVisibleRows(layout->getOutputSectionsTableView()) ||
                    hasVisibleRows(layout->getSegmentsTableView()));
}

bool checkSearchControls(QToolBar &toolBar, const QString &inputObjectName,
                         const QString &regexObjectName,
                         const QString &buttonObjectName,
                         const std::function<DMFX::SearchWindow *()> &getter,
                         const std::string &windowLabel) {
  auto *searchInput = toolBar.findChild<QLineEdit *>(inputObjectName);
  auto *regexCheckBox = toolBar.findChild<QCheckBox *>(regexObjectName);
  auto *searchButton = toolBar.findChild<QPushButton *>(buttonObjectName);
  EXPECT_NE(nullptr, searchInput) << ("find " + windowLabel + " search input");
  EXPECT_NE(nullptr, regexCheckBox)
      << ("find " + windowLabel + " wildcard checkbox");
  EXPECT_TRUE(regexCheckBox &&
              regexCheckBox->text() == QStringLiteral("Wildcard"))
      << (windowLabel + " wildcard checkbox label");
  EXPECT_NE(nullptr, searchButton)
      << ("find " + windowLabel + " search button");
  EXPECT_NE(nullptr, toolBar.findChild<QToolButton *>(
                         QStringLiteral("ColumnsToolButton")))
      << ("find " + windowLabel + " Columns button");
  if (!searchInput || !regexCheckBox || !searchButton)
    return false;

  std::cout << windowLabel << " search controls found\n";

  searchInput->clear();
  regexCheckBox->setChecked(false);
  searchButton->click();
  QApplication::processEvents();

  EXPECT_EQ(nullptr, getter())
      << (windowLabel + " empty search does not open SearchWindow");
  std::cout << windowLabel << " empty search ignored\n";

  searchInput->setText(QStringLiteral("MAIN"));
  regexCheckBox->setChecked(false);
  searchButton->click();
  QApplication::processEvents();

  DMFX::SearchWindow *searchWindow = getter();
  EXPECT_NE(nullptr, searchWindow)
      << (windowLabel + " search opens SearchWindow");
  if (searchWindow)
    std::cout << windowLabel << " search launched\n";

  searchInput->setText(QStringLiteral("*"));
  regexCheckBox->setChecked(true);
  searchButton->click();
  QApplication::processEvents();

  searchWindow = getter();
  EXPECT_TRUE(searchHasVisibleRows(searchWindow))
      << (windowLabel + " wildcard search keeps matching rows visible");
  if (searchHasVisibleRows(searchWindow))
    std::cout << windowLabel << " wildcard search verified\n";

  return true;
}

bool checkSymbolsToolbar(DMFX::SymbolsWindow &symbolsWindow) {
  QToolBar *toolBar =
      findToolBar(symbolsWindow, QStringLiteral("SymbolsToolBar"));
  EXPECT_NE(nullptr, toolBar) << "find Symbols toolbar";
  if (!toolBar)
    return false;

  QAction *homeAction =
      findAction(*toolBar, QStringLiteral("SymbolsHomeAction"));
  QAction *outputSectionsAction =
      findAction(*toolBar, QStringLiteral("SymbolsOutputSectionsAction"));
  QAction *inputSectionsAction =
      findAction(*toolBar, QStringLiteral("SymbolsInputSectionsAction"));
  QAction *inputAnalysisAction =
      findAction(*toolBar, QStringLiteral("SymbolsInputAnalysisAction"));
  EXPECT_NE(nullptr, homeAction) << "find Symbols Home action";
  EXPECT_NE(nullptr, outputSectionsAction)
      << "find Symbols Output Sections action";
  EXPECT_NE(nullptr, inputSectionsAction)
      << "find Symbols Input Sections action";
  EXPECT_NE(nullptr, inputAnalysisAction)
      << "find Symbols Input Analysis action";

  const QList<QAction *> actions = toolBar->actions();
  const int homeIndex = actions.indexOf(homeAction);
  const int outputSectionsIndex = actions.indexOf(outputSectionsAction);
  const int inputSectionsIndex = actions.indexOf(inputSectionsAction);
  const int inputAnalysisIndex = actions.indexOf(inputAnalysisAction);
  EXPECT_EQ(0, homeIndex) << "Symbols Home action order";
  EXPECT_EQ(1, outputSectionsIndex) << "Symbols Output Sections action order";
  EXPECT_EQ(2, inputSectionsIndex) << "Symbols Input Sections action order";
  EXPECT_EQ(3, inputAnalysisIndex) << "Symbols Input Analysis action order";
  std::cout << "Symbols toolbar order: Home|Output Sections|Input "
               "Sections|Input Analysis\n";

  if (homeAction)
    homeAction->trigger();
  DMFX::SummaryWindow *summaryWindow =
      symbolsWindow.getSummaryWindowForTesting();
  EXPECT_NE(nullptr, summaryWindow) << "Symbols toolbar launches Home";
  if (summaryWindow && summaryWindow->validateWindow())
    std::cout << "Symbols toolbar Home launched\n";

  if (outputSectionsAction)
    outputSectionsAction->trigger();
  DMFX::OutputSectionWindow *outputSectionWindow =
      symbolsWindow.getOutputSectionWindowForTesting();
  EXPECT_NE(nullptr, outputSectionWindow)
      << "Symbols toolbar launches Output Sections";
  if (outputSectionWindow && outputSectionWindow->validateWindow())
    std::cout << "Symbols toolbar Output Sections launched\n";

  if (inputSectionsAction)
    inputSectionsAction->trigger();
  DMFX::InputSectionWindow *inputSectionWindow =
      symbolsWindow.getInputSectionWindowForTesting();
  EXPECT_NE(nullptr, inputSectionWindow)
      << "Symbols toolbar launches Input Sections";
  if (inputSectionWindow && inputSectionWindow->validateWindow())
    std::cout << "Symbols toolbar Input Sections launched\n";

  if (inputAnalysisAction)
    inputAnalysisAction->trigger();
  DMFX::InputAnalysisWindow *inputAnalysisWindow =
      symbolsWindow.getInputAnalysisWindowForTesting();
  EXPECT_NE(nullptr, inputAnalysisWindow)
      << "Symbols toolbar launches Input Analysis";
  if (inputAnalysisWindow && inputAnalysisWindow->validateWindow())
    std::cout << "Symbols toolbar Input Analysis launched\n";

  checkSearchControls(
      *toolBar, QStringLiteral("SymbolsSearchInput"),
      QStringLiteral("SymbolsRegexCheckbox"),
      QStringLiteral("SymbolsSearchButton"),
      [&]() { return symbolsWindow.getSearchWindowForTesting(); },
      "Symbols toolbar");

  return true;
}

bool checkInputAnalysisToolbar(DMFX::InputAnalysisWindow &inputAnalysisWindow) {
  QToolBar *toolBar =
      findToolBar(inputAnalysisWindow, QStringLiteral("InputAnalysisToolBar"));
  EXPECT_NE(nullptr, toolBar) << "find Input Analysis toolbar";
  if (!toolBar)
    return false;

  QAction *homeAction =
      findAction(*toolBar, QStringLiteral("InputAnalysisHomeAction"));
  QAction *outputSectionsAction =
      findAction(*toolBar, QStringLiteral("InputAnalysisOutputSectionsAction"));
  QAction *inputSectionsAction =
      findAction(*toolBar, QStringLiteral("InputAnalysisInputSectionsAction"));
  QAction *symbolsAction =
      findAction(*toolBar, QStringLiteral("InputAnalysisSymbolsAction"));
  EXPECT_NE(nullptr, homeAction) << "find Input Analysis Home action";
  EXPECT_NE(nullptr, outputSectionsAction)
      << "find Input Analysis Output Sections action";
  EXPECT_NE(nullptr, inputSectionsAction)
      << "find Input Analysis Input Sections action";
  EXPECT_NE(nullptr, symbolsAction) << "find Input Analysis Symbols action";

  const QList<QAction *> actions = toolBar->actions();
  const int homeIndex = actions.indexOf(homeAction);
  const int outputSectionsIndex = actions.indexOf(outputSectionsAction);
  const int inputSectionsIndex = actions.indexOf(inputSectionsAction);
  const int symbolsIndex = actions.indexOf(symbolsAction);
  EXPECT_EQ(0, homeIndex) << "Input Analysis Home action order";
  EXPECT_EQ(1, outputSectionsIndex)
      << "Input Analysis Output Sections action order";
  EXPECT_EQ(2, inputSectionsIndex)
      << "Input Analysis Input Sections action order";
  EXPECT_EQ(3, symbolsIndex) << "Input Analysis Symbols action order";
  std::cout << "Input Analysis toolbar order: Home|Output Sections|Input "
               "Sections|Symbols\n";

  if (homeAction)
    homeAction->trigger();
  DMFX::SummaryWindow *summaryWindow =
      inputAnalysisWindow.getSummaryWindowForTesting();
  EXPECT_NE(nullptr, summaryWindow) << "Input Analysis toolbar launches Home";
  if (summaryWindow && summaryWindow->validateWindow())
    std::cout << "Input Analysis toolbar Home launched\n";

  if (outputSectionsAction)
    outputSectionsAction->trigger();
  DMFX::OutputSectionWindow *outputSectionWindow =
      inputAnalysisWindow.getOutputSectionWindowForTesting();
  EXPECT_NE(nullptr, outputSectionWindow)
      << "Input Analysis toolbar launches Output Sections";
  if (outputSectionWindow && outputSectionWindow->validateWindow())
    std::cout << "Input Analysis toolbar Output Sections launched\n";

  if (inputSectionsAction)
    inputSectionsAction->trigger();
  DMFX::InputSectionWindow *inputSectionWindow =
      inputAnalysisWindow.getInputSectionWindowForTesting();
  EXPECT_NE(nullptr, inputSectionWindow)
      << "Input Analysis toolbar launches Input Sections";
  if (inputSectionWindow && inputSectionWindow->validateWindow())
    std::cout << "Input Analysis toolbar Input Sections launched\n";

  if (symbolsAction)
    symbolsAction->trigger();
  DMFX::SymbolsWindow *symbolsWindow =
      inputAnalysisWindow.getSymbolsWindowForTesting();
  EXPECT_NE(nullptr, symbolsWindow)
      << "Input Analysis toolbar launches Symbols";
  if (symbolsWindow && symbolsWindow->validateWindow())
    std::cout << "Input Analysis toolbar Symbols launched\n";

  checkSearchControls(
      *toolBar, QStringLiteral("InputAnalysisSearchInput"),
      QStringLiteral("InputAnalysisRegexCheckbox"),
      QStringLiteral("InputAnalysisSearchButton"),
      [&]() { return inputAnalysisWindow.getSearchWindowForTesting(); },
      "Input Analysis toolbar");

  return true;
}

bool checkOutputSectionsToolbar(
    DMFX::OutputSectionWindow &outputSectionWindow) {
  QToolBar *toolBar =
      findToolBar(outputSectionWindow, QStringLiteral("OutputSectionToolBar"));
  EXPECT_NE(nullptr, toolBar) << "find Output Sections toolbar";
  if (!toolBar)
    return false;

  QAction *homeAction =
      findAction(*toolBar, QStringLiteral("OutputSectionsHomeAction"));
  QAction *symbolsAction =
      findAction(*toolBar, QStringLiteral("OutputSectionsSymbolsAction"));
  QAction *inputAnalysisAction =
      findAction(*toolBar, QStringLiteral("OutputSectionsInputAnalysisAction"));
  QAction *inputSectionsAction =
      findAction(*toolBar, QStringLiteral("OutputSectionsInputSectionsAction"));
  EXPECT_NE(nullptr, homeAction) << "find Output Sections Home action";
  EXPECT_NE(nullptr, symbolsAction) << "find Output Sections Symbols action";
  EXPECT_NE(nullptr, inputAnalysisAction)
      << "find Output Sections Input Analysis action";
  EXPECT_NE(nullptr, inputSectionsAction)
      << "find Output Sections Input Sections action";
  const bool hasGarbageCollectedSectionsAction = hasActionText(
      *toolBar, QStringLiteral("&Open Garbage Collected Input Sections"));
  const bool hasMemoryLayoutAction =
      hasActionText(*toolBar, QStringLiteral("&Open Memory Layout View"));
  const bool hasPreferencesAction =
      hasActionText(*toolBar, QStringLiteral("&Open Preferences"));
  const bool hasQuitAction = hasActionText(*toolBar, QStringLiteral("&Quit"));
  EXPECT_FALSE(hasGarbageCollectedSectionsAction)
      << "Output Sections omits Garbage Collected Input Sections action";
  EXPECT_FALSE(hasMemoryLayoutAction)
      << "Output Sections omits Memory Layout View action";
  EXPECT_FALSE(hasPreferencesAction)
      << "Output Sections omits Open Preferences action";
  EXPECT_FALSE(hasQuitAction) << "Output Sections omits Quit action";
  if (!hasGarbageCollectedSectionsAction)
    std::cout << "Output Sections toolbar omits Garbage Collected Input "
                 "Sections action\n";
  if (!hasMemoryLayoutAction)
    std::cout << "Output Sections toolbar omits Memory Layout View action\n";
  if (!hasPreferencesAction)
    std::cout << "Output Sections toolbar omits Open Preferences action\n";
  if (!hasQuitAction)
    std::cout << "Output Sections toolbar omits Quit action\n";

  const QList<QAction *> actions = toolBar->actions();
  const int homeIndex = actions.indexOf(homeAction);
  const int symbolsIndex = actions.indexOf(symbolsAction);
  const int inputAnalysisIndex = actions.indexOf(inputAnalysisAction);
  const int inputSectionsIndex = actions.indexOf(inputSectionsAction);
  EXPECT_TRUE(homeIndex >= 0) << "Output Sections Home action index";
  EXPECT_TRUE(symbolsIndex >= 0) << "Output Sections Symbols action index";
  EXPECT_TRUE(inputAnalysisIndex >= 0)
      << "Output Sections Input Analysis action index";
  EXPECT_TRUE(homeIndex < symbolsIndex)
      << "Output Sections Home action appears before Symbols action";
  EXPECT_TRUE(symbolsIndex < inputAnalysisIndex)
      << "Output Sections Symbols action appears before Input Analysis action";
  EXPECT_TRUE(inputSectionsIndex > inputAnalysisIndex)
      << "Output Sections Input Sections action appears after Input Analysis";
  std::cout << "Output Sections toolbar order: Home|Symbols|Input "
               "Analysis|Input Sections\n";

  if (homeAction)
    homeAction->trigger();
  DMFX::SummaryWindow *summaryWindow =
      outputSectionWindow.getSummaryWindowForTesting();
  EXPECT_NE(nullptr, summaryWindow) << "Output Sections toolbar launches Home";
  if (summaryWindow && summaryWindow->validateWindow())
    std::cout << "Output Sections toolbar Home launched\n";

  if (symbolsAction)
    symbolsAction->trigger();
  DMFX::SymbolsWindow *symbolsWindow =
      outputSectionWindow.getSymbolsWindowForTesting();
  EXPECT_NE(nullptr, symbolsWindow)
      << "Output Sections toolbar launches Symbols";
  if (symbolsWindow && symbolsWindow->validateWindow())
    std::cout << "Output Sections toolbar Symbols launched\n";

  if (inputAnalysisAction)
    inputAnalysisAction->trigger();
  DMFX::InputAnalysisWindow *inputAnalysisWindow =
      outputSectionWindow.getInputAnalysisWindowForTesting();
  EXPECT_NE(nullptr, inputAnalysisWindow)
      << "Output Sections toolbar launches Input Analysis";
  if (inputAnalysisWindow && inputAnalysisWindow->validateWindow())
    std::cout << "Output Sections toolbar Input Analysis launched\n";

  if (inputSectionsAction)
    inputSectionsAction->trigger();
  DMFX::InputSectionWindow *inputSectionWindow =
      outputSectionWindow.getInputSectionWindowForTesting();
  EXPECT_NE(nullptr, inputSectionWindow)
      << "Output Sections toolbar launches Input Sections";
  if (inputSectionWindow && inputSectionWindow->validateWindow())
    std::cout << "Output Sections toolbar Input Sections launched\n";

  checkSearchControls(
      *toolBar, QStringLiteral("OutputSectionsSearchInput"),
      QStringLiteral("OutputSectionsRegexCheckbox"),
      QStringLiteral("OutputSectionsSearchButton"),
      [&]() { return outputSectionWindow.getSearchWindowForTesting(); },
      "Output Sections toolbar");

  return true;
}

bool checkInputSectionsToolbar(DMFX::InputSectionWindow &inputSectionWindow) {
  QToolBar *toolBar =
      findToolBar(inputSectionWindow, QStringLiteral("InputSectionToolBar"));
  EXPECT_NE(nullptr, toolBar) << "find Input Sections toolbar";
  if (!toolBar)
    return false;

  QAction *homeAction =
      findAction(*toolBar, QStringLiteral("InputSectionsHomeAction"));
  QAction *outputSectionsAction =
      findAction(*toolBar, QStringLiteral("InputSectionsOutputSectionsAction"));
  QAction *symbolsAction =
      findAction(*toolBar, QStringLiteral("InputSectionsSymbolsAction"));
  QAction *inputAnalysisAction =
      findAction(*toolBar, QStringLiteral("InputSectionsInputAnalysisAction"));
  EXPECT_NE(nullptr, homeAction) << "find Input Sections Home action";
  EXPECT_NE(nullptr, outputSectionsAction)
      << "find Input Sections Output Sections action";
  EXPECT_NE(nullptr, symbolsAction) << "find Input Sections Symbols action";
  EXPECT_NE(nullptr, inputAnalysisAction)
      << "find Input Sections Input Analysis action";

  const QList<QAction *> actions = toolBar->actions();
  const int homeIndex = actions.indexOf(homeAction);
  const int outputSectionsIndex = actions.indexOf(outputSectionsAction);
  const int symbolsIndex = actions.indexOf(symbolsAction);
  const int inputAnalysisIndex = actions.indexOf(inputAnalysisAction);
  EXPECT_EQ(0, homeIndex) << "Input Sections Home action order";
  EXPECT_EQ(1, outputSectionsIndex)
      << "Input Sections Output Sections action order";
  EXPECT_EQ(2, symbolsIndex) << "Input Sections Symbols action order";
  EXPECT_EQ(3, inputAnalysisIndex)
      << "Input Sections Input Analysis action order";
  std::cout << "Input Sections toolbar order: Home|Output "
               "Sections|Symbols|Input Analysis\n";

  if (homeAction)
    homeAction->trigger();
  DMFX::SummaryWindow *summaryWindow =
      inputSectionWindow.getSummaryWindowForTesting();
  EXPECT_NE(nullptr, summaryWindow) << "Input Sections toolbar launches Home";
  if (summaryWindow && summaryWindow->validateWindow())
    std::cout << "Input Sections toolbar Home launched\n";

  if (outputSectionsAction)
    outputSectionsAction->trigger();
  DMFX::OutputSectionWindow *outputSectionWindow =
      inputSectionWindow.getOutputSectionWindowForTesting();
  EXPECT_NE(nullptr, outputSectionWindow)
      << "Input Sections toolbar launches Output Sections";
  if (outputSectionWindow && outputSectionWindow->validateWindow())
    std::cout << "Input Sections toolbar Output Sections launched\n";

  if (symbolsAction)
    symbolsAction->trigger();
  DMFX::SymbolsWindow *symbolsWindow =
      inputSectionWindow.getSymbolsWindowForTesting();
  EXPECT_NE(nullptr, symbolsWindow)
      << "Input Sections toolbar launches Symbols";
  if (symbolsWindow && symbolsWindow->validateWindow())
    std::cout << "Input Sections toolbar Symbols launched\n";

  if (inputAnalysisAction)
    inputAnalysisAction->trigger();
  DMFX::InputAnalysisWindow *inputAnalysisWindow =
      inputSectionWindow.getInputAnalysisWindowForTesting();
  EXPECT_NE(nullptr, inputAnalysisWindow)
      << "Input Sections toolbar launches Input Analysis";
  if (inputAnalysisWindow && inputAnalysisWindow->validateWindow())
    std::cout << "Input Sections toolbar Input Analysis launched\n";

  checkSearchControls(
      *toolBar, QStringLiteral("InputSectionsSearchInput"),
      QStringLiteral("InputSectionsRegexCheckbox"),
      QStringLiteral("InputSectionsSearchButton"),
      [&]() { return inputSectionWindow.getSearchWindowForTesting(); },
      "Input Sections toolbar");

  return true;
}
} // namespace

TEST(ViewToolbars, SearchesFiltersAndRestoresViewColumns) {
  const int argc = DMFXTest::argumentCount();
  char **argv = DMFXTest::arguments();
  if (argc != 2 && argc != 3) {
    std::cerr << "usage: " << argv[0] << " <map-file>\n";
    std::cerr << "   or: " << argv[0] << " --archive <archive-file>\n";
    FAIL() << "Invalid probe arguments";
  }

  DMFX::MapConfig config;
  if (argc == 3) {
    if (std::string(argv[1]) != "--archive") {
      std::cerr
          << "error: expected --archive when two arguments are provided\n";
      FAIL() << "Invalid probe arguments";
    }
    config.setArchiveFileName(argv[2]);
  } else {
    config.setMapFileName(argv[1]);
  }
  DMFX::MapData mapData(&config);
  EXPECT_EQ(0, mapData.readBinaryMap()) << "readBinaryMap";

  DMFX::DMFXInfo dInfo;
  DMFX::SymbolsWindow symbolsWindow(&config, &dInfo, &mapData, nullptr);
  EXPECT_TRUE(symbolsWindow.validateWindow()) << "validate Symbols window";
  checkSymbolsToolbar(symbolsWindow);

  DMFX::InputAnalysisWindow inputAnalysisWindow(&config, &dInfo, &mapData,
                                                nullptr);
  EXPECT_TRUE(inputAnalysisWindow.validateWindow())
      << "validate Input Analysis window";
  checkInputAnalysisToolbar(inputAnalysisWindow);

  DMFX::InputSectionWindow inputSectionWindow(&config, &dInfo, &mapData,
                                              nullptr);
  EXPECT_TRUE(inputSectionWindow.validateWindow())
      << "validate Input Sections window";
  checkInputSectionsToolbar(inputSectionWindow);

  DMFX::OutputSectionWindow outputSectionWindow(&config, &dInfo, &mapData,
                                                nullptr);
  EXPECT_TRUE(outputSectionWindow.validateWindow())
      << "validate Output Sections window";
  checkOutputSectionsToolbar(outputSectionWindow);

  DMFX::DMFXContext::deleteDefaultContext();

  if (testing::Test::HasFailure())
    return;

  std::cout << "View toolbar probe passed\n";
}
