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
int Failures = 0;

void expectTrue(bool condition, const std::string &what) {
  if (condition)
    return;
  std::cerr << "FAIL: " << what << "\n";
  ++Failures;
}

void expectEqual(int actual, int expected, const std::string &what) {
  if (actual == expected)
    return;
  std::cerr << "FAIL: " << what << " expected " << expected << " got " << actual
            << "\n";
  ++Failures;
}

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
  expectTrue(searchInput != nullptr, "find " + windowLabel + " search input");
  expectTrue(regexCheckBox != nullptr,
             "find " + windowLabel + " wildcard checkbox");
  expectTrue(regexCheckBox &&
                 regexCheckBox->text() == QStringLiteral("Wildcard"),
             windowLabel + " wildcard checkbox label");
  expectTrue(searchButton != nullptr, "find " + windowLabel + " search button");
  expectTrue(toolBar.findChild<QToolButton *>(
                 QStringLiteral("ColumnsToolButton")) != nullptr,
             "find " + windowLabel + " Columns button");
  if (!searchInput || !regexCheckBox || !searchButton)
    return false;

  std::cout << windowLabel << " search controls found\n";

  searchInput->clear();
  regexCheckBox->setChecked(false);
  searchButton->click();
  QApplication::processEvents();

  expectTrue(getter() == nullptr,
             windowLabel + " empty search does not open SearchWindow");
  std::cout << windowLabel << " empty search ignored\n";

  searchInput->setText(QStringLiteral("MAIN"));
  regexCheckBox->setChecked(false);
  searchButton->click();
  QApplication::processEvents();

  DMFX::SearchWindow *searchWindow = getter();
  expectTrue(searchWindow != nullptr,
             windowLabel + " search opens SearchWindow");
  if (searchWindow)
    std::cout << windowLabel << " search launched\n";

  searchInput->setText(QStringLiteral("*"));
  regexCheckBox->setChecked(true);
  searchButton->click();
  QApplication::processEvents();

  searchWindow = getter();
  expectTrue(searchHasVisibleRows(searchWindow),
             windowLabel + " wildcard search keeps matching rows visible");
  if (searchHasVisibleRows(searchWindow))
    std::cout << windowLabel << " wildcard search verified\n";

  return true;
}

bool checkSymbolsToolbar(DMFX::SymbolsWindow &symbolsWindow) {
  QToolBar *toolBar =
      findToolBar(symbolsWindow, QStringLiteral("SymbolsToolBar"));
  expectTrue(toolBar != nullptr, "find Symbols toolbar");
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
  expectTrue(homeAction != nullptr, "find Symbols Home action");
  expectTrue(outputSectionsAction != nullptr,
             "find Symbols Output Sections action");
  expectTrue(inputSectionsAction != nullptr,
             "find Symbols Input Sections action");
  expectTrue(inputAnalysisAction != nullptr,
             "find Symbols Input Analysis action");

  const QList<QAction *> actions = toolBar->actions();
  const int homeIndex = actions.indexOf(homeAction);
  const int outputSectionsIndex = actions.indexOf(outputSectionsAction);
  const int inputSectionsIndex = actions.indexOf(inputSectionsAction);
  const int inputAnalysisIndex = actions.indexOf(inputAnalysisAction);
  expectEqual(homeIndex, 0, "Symbols Home action order");
  expectEqual(outputSectionsIndex, 1, "Symbols Output Sections action order");
  expectEqual(inputSectionsIndex, 2, "Symbols Input Sections action order");
  expectEqual(inputAnalysisIndex, 3, "Symbols Input Analysis action order");
  std::cout << "Symbols toolbar order: Home|Output Sections|Input "
               "Sections|Input Analysis\n";

  if (homeAction)
    homeAction->trigger();
  DMFX::SummaryWindow *summaryWindow =
      symbolsWindow.getSummaryWindowForTesting();
  expectTrue(summaryWindow != nullptr, "Symbols toolbar launches Home");
  if (summaryWindow && summaryWindow->validateWindow())
    std::cout << "Symbols toolbar Home launched\n";

  if (outputSectionsAction)
    outputSectionsAction->trigger();
  DMFX::OutputSectionWindow *outputSectionWindow =
      symbolsWindow.getOutputSectionWindowForTesting();
  expectTrue(outputSectionWindow != nullptr,
             "Symbols toolbar launches Output Sections");
  if (outputSectionWindow && outputSectionWindow->validateWindow())
    std::cout << "Symbols toolbar Output Sections launched\n";

  if (inputSectionsAction)
    inputSectionsAction->trigger();
  DMFX::InputSectionWindow *inputSectionWindow =
      symbolsWindow.getInputSectionWindowForTesting();
  expectTrue(inputSectionWindow != nullptr,
             "Symbols toolbar launches Input Sections");
  if (inputSectionWindow && inputSectionWindow->validateWindow())
    std::cout << "Symbols toolbar Input Sections launched\n";

  if (inputAnalysisAction)
    inputAnalysisAction->trigger();
  DMFX::InputAnalysisWindow *inputAnalysisWindow =
      symbolsWindow.getInputAnalysisWindowForTesting();
  expectTrue(inputAnalysisWindow != nullptr,
             "Symbols toolbar launches Input Analysis");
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
  expectTrue(toolBar != nullptr, "find Input Analysis toolbar");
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
  expectTrue(homeAction != nullptr, "find Input Analysis Home action");
  expectTrue(outputSectionsAction != nullptr,
             "find Input Analysis Output Sections action");
  expectTrue(inputSectionsAction != nullptr,
             "find Input Analysis Input Sections action");
  expectTrue(symbolsAction != nullptr, "find Input Analysis Symbols action");

  const QList<QAction *> actions = toolBar->actions();
  const int homeIndex = actions.indexOf(homeAction);
  const int outputSectionsIndex = actions.indexOf(outputSectionsAction);
  const int inputSectionsIndex = actions.indexOf(inputSectionsAction);
  const int symbolsIndex = actions.indexOf(symbolsAction);
  expectEqual(homeIndex, 0, "Input Analysis Home action order");
  expectEqual(outputSectionsIndex, 1,
              "Input Analysis Output Sections action order");
  expectEqual(inputSectionsIndex, 2,
              "Input Analysis Input Sections action order");
  expectEqual(symbolsIndex, 3, "Input Analysis Symbols action order");
  std::cout << "Input Analysis toolbar order: Home|Output Sections|Input "
               "Sections|Symbols\n";

  if (homeAction)
    homeAction->trigger();
  DMFX::SummaryWindow *summaryWindow =
      inputAnalysisWindow.getSummaryWindowForTesting();
  expectTrue(summaryWindow != nullptr, "Input Analysis toolbar launches Home");
  if (summaryWindow && summaryWindow->validateWindow())
    std::cout << "Input Analysis toolbar Home launched\n";

  if (outputSectionsAction)
    outputSectionsAction->trigger();
  DMFX::OutputSectionWindow *outputSectionWindow =
      inputAnalysisWindow.getOutputSectionWindowForTesting();
  expectTrue(outputSectionWindow != nullptr,
             "Input Analysis toolbar launches Output Sections");
  if (outputSectionWindow && outputSectionWindow->validateWindow())
    std::cout << "Input Analysis toolbar Output Sections launched\n";

  if (inputSectionsAction)
    inputSectionsAction->trigger();
  DMFX::InputSectionWindow *inputSectionWindow =
      inputAnalysisWindow.getInputSectionWindowForTesting();
  expectTrue(inputSectionWindow != nullptr,
             "Input Analysis toolbar launches Input Sections");
  if (inputSectionWindow && inputSectionWindow->validateWindow())
    std::cout << "Input Analysis toolbar Input Sections launched\n";

  if (symbolsAction)
    symbolsAction->trigger();
  DMFX::SymbolsWindow *symbolsWindow =
      inputAnalysisWindow.getSymbolsWindowForTesting();
  expectTrue(symbolsWindow != nullptr,
             "Input Analysis toolbar launches Symbols");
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
  expectTrue(toolBar != nullptr, "find Output Sections toolbar");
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
  expectTrue(homeAction != nullptr, "find Output Sections Home action");
  expectTrue(symbolsAction != nullptr, "find Output Sections Symbols action");
  expectTrue(inputAnalysisAction != nullptr,
             "find Output Sections Input Analysis action");
  expectTrue(inputSectionsAction != nullptr,
             "find Output Sections Input Sections action");
  const bool hasGarbageCollectedSectionsAction = hasActionText(
      *toolBar, QStringLiteral("&Open Garbage Collected Input Sections"));
  const bool hasMemoryLayoutAction =
      hasActionText(*toolBar, QStringLiteral("&Open Memory Layout View"));
  const bool hasPreferencesAction =
      hasActionText(*toolBar, QStringLiteral("&Open Preferences"));
  const bool hasQuitAction = hasActionText(*toolBar, QStringLiteral("&Quit"));
  expectTrue(!hasGarbageCollectedSectionsAction,
             "Output Sections omits Garbage Collected Input Sections action");
  expectTrue(!hasMemoryLayoutAction,
             "Output Sections omits Memory Layout View action");
  expectTrue(!hasPreferencesAction,
             "Output Sections omits Open Preferences action");
  expectTrue(!hasQuitAction, "Output Sections omits Quit action");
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
  expectTrue(homeIndex >= 0, "Output Sections Home action index");
  expectTrue(symbolsIndex >= 0, "Output Sections Symbols action index");
  expectTrue(inputAnalysisIndex >= 0,
             "Output Sections Input Analysis action index");
  expectTrue(homeIndex < symbolsIndex,
             "Output Sections Home action appears before Symbols action");
  expectTrue(
      symbolsIndex < inputAnalysisIndex,
      "Output Sections Symbols action appears before Input Analysis action");
  expectTrue(
      inputSectionsIndex > inputAnalysisIndex,
      "Output Sections Input Sections action appears after Input Analysis");
  std::cout << "Output Sections toolbar order: Home|Symbols|Input "
               "Analysis|Input Sections\n";

  if (homeAction)
    homeAction->trigger();
  DMFX::SummaryWindow *summaryWindow =
      outputSectionWindow.getSummaryWindowForTesting();
  expectTrue(summaryWindow != nullptr, "Output Sections toolbar launches Home");
  if (summaryWindow && summaryWindow->validateWindow())
    std::cout << "Output Sections toolbar Home launched\n";

  if (symbolsAction)
    symbolsAction->trigger();
  DMFX::SymbolsWindow *symbolsWindow =
      outputSectionWindow.getSymbolsWindowForTesting();
  expectTrue(symbolsWindow != nullptr,
             "Output Sections toolbar launches Symbols");
  if (symbolsWindow && symbolsWindow->validateWindow())
    std::cout << "Output Sections toolbar Symbols launched\n";

  if (inputAnalysisAction)
    inputAnalysisAction->trigger();
  DMFX::InputAnalysisWindow *inputAnalysisWindow =
      outputSectionWindow.getInputAnalysisWindowForTesting();
  expectTrue(inputAnalysisWindow != nullptr,
             "Output Sections toolbar launches Input Analysis");
  if (inputAnalysisWindow && inputAnalysisWindow->validateWindow())
    std::cout << "Output Sections toolbar Input Analysis launched\n";

  if (inputSectionsAction)
    inputSectionsAction->trigger();
  DMFX::InputSectionWindow *inputSectionWindow =
      outputSectionWindow.getInputSectionWindowForTesting();
  expectTrue(inputSectionWindow != nullptr,
             "Output Sections toolbar launches Input Sections");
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
  expectTrue(toolBar != nullptr, "find Input Sections toolbar");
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
  expectTrue(homeAction != nullptr, "find Input Sections Home action");
  expectTrue(outputSectionsAction != nullptr,
             "find Input Sections Output Sections action");
  expectTrue(symbolsAction != nullptr, "find Input Sections Symbols action");
  expectTrue(inputAnalysisAction != nullptr,
             "find Input Sections Input Analysis action");

  const QList<QAction *> actions = toolBar->actions();
  const int homeIndex = actions.indexOf(homeAction);
  const int outputSectionsIndex = actions.indexOf(outputSectionsAction);
  const int symbolsIndex = actions.indexOf(symbolsAction);
  const int inputAnalysisIndex = actions.indexOf(inputAnalysisAction);
  expectEqual(homeIndex, 0, "Input Sections Home action order");
  expectEqual(outputSectionsIndex, 1,
              "Input Sections Output Sections action order");
  expectEqual(symbolsIndex, 2, "Input Sections Symbols action order");
  expectEqual(inputAnalysisIndex, 3,
              "Input Sections Input Analysis action order");
  std::cout << "Input Sections toolbar order: Home|Output "
               "Sections|Symbols|Input Analysis\n";

  if (homeAction)
    homeAction->trigger();
  DMFX::SummaryWindow *summaryWindow =
      inputSectionWindow.getSummaryWindowForTesting();
  expectTrue(summaryWindow != nullptr, "Input Sections toolbar launches Home");
  if (summaryWindow && summaryWindow->validateWindow())
    std::cout << "Input Sections toolbar Home launched\n";

  if (outputSectionsAction)
    outputSectionsAction->trigger();
  DMFX::OutputSectionWindow *outputSectionWindow =
      inputSectionWindow.getOutputSectionWindowForTesting();
  expectTrue(outputSectionWindow != nullptr,
             "Input Sections toolbar launches Output Sections");
  if (outputSectionWindow && outputSectionWindow->validateWindow())
    std::cout << "Input Sections toolbar Output Sections launched\n";

  if (symbolsAction)
    symbolsAction->trigger();
  DMFX::SymbolsWindow *symbolsWindow =
      inputSectionWindow.getSymbolsWindowForTesting();
  expectTrue(symbolsWindow != nullptr,
             "Input Sections toolbar launches Symbols");
  if (symbolsWindow && symbolsWindow->validateWindow())
    std::cout << "Input Sections toolbar Symbols launched\n";

  if (inputAnalysisAction)
    inputAnalysisAction->trigger();
  DMFX::InputAnalysisWindow *inputAnalysisWindow =
      inputSectionWindow.getInputAnalysisWindowForTesting();
  expectTrue(inputAnalysisWindow != nullptr,
             "Input Sections toolbar launches Input Analysis");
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

int main(int argc, char **argv) {
  if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
  QApplication app(argc, argv);

  if (argc != 2 && argc != 3) {
    std::cerr << "usage: " << argv[0] << " <map-file>\n";
    std::cerr << "   or: " << argv[0] << " --archive <archive-file>\n";
    return 2;
  }

  DMFX::MapConfig config;
  if (argc == 3) {
    if (std::string(argv[1]) != "--archive") {
      std::cerr
          << "error: expected --archive when two arguments are provided\n";
      return 2;
    }
    config.setArchiveFileName(argv[2]);
  } else {
    config.setMapFileName(argv[1]);
  }
  DMFX::MapData mapData(&config);
  expectEqual(mapData.readBinaryMap(), 0, "readBinaryMap");

  DMFX::DMFXInfo dInfo;
  DMFX::SymbolsWindow symbolsWindow(&config, &dInfo, &mapData, nullptr);
  expectTrue(symbolsWindow.validateWindow(), "validate Symbols window");
  checkSymbolsToolbar(symbolsWindow);

  DMFX::InputAnalysisWindow inputAnalysisWindow(&config, &dInfo, &mapData,
                                                nullptr);
  expectTrue(inputAnalysisWindow.validateWindow(),
             "validate Input Analysis window");
  checkInputAnalysisToolbar(inputAnalysisWindow);

  DMFX::InputSectionWindow inputSectionWindow(&config, &dInfo, &mapData,
                                              nullptr);
  expectTrue(inputSectionWindow.validateWindow(),
             "validate Input Sections window");
  checkInputSectionsToolbar(inputSectionWindow);

  DMFX::OutputSectionWindow outputSectionWindow(&config, &dInfo, &mapData,
                                                nullptr);
  expectTrue(outputSectionWindow.validateWindow(),
             "validate Output Sections window");
  checkOutputSectionsToolbar(outputSectionWindow);

  DMFX::DMFXContext::deleteDefaultContext();

  if (Failures != 0)
    return 1;

  std::cout << "View toolbar probe passed\n";
  return 0;
}
