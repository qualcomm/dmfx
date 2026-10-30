#include "CommandLineDriver.h"

#include <QAction>
#include <QApplication>
#include <QByteArray>
#include <QMessageBox>
#include <QTimer>
#include <QToolBar>
#include <QWidget>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/InputAnalysisWindow.h>
#include <dm/Layout/InputSectionWindow.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/RulesWindow.h>
#include <dm/Layout/SegmentsWindow.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Layout/SymbolsWindow.h>
#include <dm/Widgets/MapInfoTableView.h>

#include <cstdint>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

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

void expectMapHeaderFields(const DMFX::MapInfoTableView &view,
                           const DMFX::MapData::MapHeader &header) {
  std::vector<std::pair<QString, QString>> expected;
  auto add = [&](const char *field, const std::string &value) {
    if (!value.empty())
      expected.emplace_back(field, QString::fromStdString(value));
  };
  auto addUnsigned = [&](const char *field, uint64_t value) {
    expected.emplace_back(field, QString::number(value));
  };

  add("Vendor", header.vendor_name);
  add("Version", header.version_info);
  add("Map Version", header.map_file_major_minor_version);
  add("Architecture", header.architecture_name);
  add("Target Vendor", header.target_vendor_name);
  add("OS", header.os_name);
  add("CPU Arch Version", header.cpu_arch_version);
  add("Target Triple", header.target_triple);
  add("Target Emulation", header.target_emulation);
  add("Link Type", header.link_type);
  add("Linker Command Line", header.linker_command_line);
  add("Launch Directory", header.link_launch_directory);
  addUnsigned("Address Size", header.address_size);
  addUnsigned("Max GP Size", header.max_gp_size);
  addUnsigned("ABI Page Size", header.abi_page_size);

  expectEqual(view.rowCount(), static_cast<int>(expected.size()),
              "Map Info row count");
  for (const auto &[expectedField, expectedValue] : expected) {
    bool found = false;
    for (int row = 0; row < view.rowCount(); ++row) {
      const QTableWidgetItem *field = view.item(row, 0);
      if (!field || field->text() != expectedField)
        continue;
      const QTableWidgetItem *value = view.item(row, 1);
      expectTrue(value && value->text() == expectedValue,
                 "Map Info value for " + expectedField.toStdString());
      found = true;
      break;
    }
    expectTrue(found, "Map Info field " + expectedField.toStdString());
  }
}

} // namespace

int main(int argc, char **argv) {
  if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
  QApplication app(argc, argv);

  DMFX::CommandLine::Driver driver(app);
  const auto options = driver.parseCommandLineOptions();
  expectTrue(options.has_value(), "parse command line");
  if (!options)
    return 1;

  expectTrue(options->hasSingleInput(), "single input provided");
  expectTrue(options->isSummaryMode(), "default launch mode is summary");
  std::cout << "Launch mode: Summary\n";

  DMFX::MapConfig config;
  expectTrue(options->configureSingleInput(config), "configure single input");

  DMFX::MapData mapData(&config);
  expectEqual(mapData.readBinaryMap(), 0, "readBinaryMap");

  DMFX::DMFXInfo dInfo;
  DMFX::SummaryWindow summaryWindow(&config, &dInfo, &mapData, {}, nullptr);
  expectTrue(summaryWindow.validateWindow(), "validate summary window");

  auto *mapInfoTable = summaryWindow.findChild<DMFX::MapInfoTableView *>();
  expectTrue(mapInfoTable != nullptr, "find Map Info table");
  if (mapInfoTable)
    expectMapHeaderFields(*mapInfoTable, mapData.getMapFile().header);

  QToolBar *toolBar = findSummaryToolbar(summaryWindow);
  expectTrue(toolBar != nullptr, "find summary toolbar");
  if (!toolBar) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  QAction *outputSectionsAction =
      findAction(*toolBar, QStringLiteral("OutputSectionsAction"));
  QAction *rulesAction = findAction(*toolBar, QStringLiteral("RulesAction"));
  QAction *inputSectionsAction =
      findAction(*toolBar, QStringLiteral("InputSectionsAction"));
  QAction *symbolsAction =
      findAction(*toolBar, QStringLiteral("SymbolsAction"));
  QAction *inputAnalysisAction =
      findAction(*toolBar, QStringLiteral("InputAnalysisAction"));
  QAction *segmentsAction =
      findAction(*toolBar, QStringLiteral("SegmentsAction"));
  QAction *quitAction =
      findAction(*toolBar, QStringLiteral("SummaryQuitAction"));
  expectTrue(quitAction != nullptr, "find Summary Quit action");

  bool quitConfirmationShown = false;
  QTimer confirmationCloser;
  confirmationCloser.setInterval(0);
  QObject::connect(&confirmationCloser, &QTimer::timeout, [&]() {
    auto *messageBox =
        qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
    if (!messageBox)
      return;
    quitConfirmationShown =
        messageBox->windowTitle() == QStringLiteral("DMFX") &&
        messageBox->text() == QStringLiteral("Exit DMFX?\n");
    messageBox->done(QMessageBox::No);
    confirmationCloser.stop();
  });
  confirmationCloser.start();
  if (quitAction)
    quitAction->trigger();
  app.processEvents();
  confirmationCloser.stop();
  expectTrue(quitConfirmationShown, "Summary Quit shows confirmation dialog");

  const bool hasOutputSections = mapData.hasOutputSections();
  expectTrue(summaryWindow.hasOutputSections() == hasOutputSections,
             "Summary window matches model output section state");
  if (hasOutputSections) {
    expectTrue(outputSectionsAction != nullptr, "find Output Sections action");
    expectTrue(rulesAction != nullptr, "find Rules action");
  } else {
    expectTrue(outputSectionsAction == nullptr,
               "hide Output Sections action without output sections");
    expectTrue(rulesAction == nullptr,
               "hide Rules action without output sections");
  }
  expectTrue(inputSectionsAction != nullptr, "find Input Sections action");
  expectTrue(symbolsAction != nullptr, "find Symbols action");
  expectTrue(inputAnalysisAction != nullptr, "find Input Analysis action");
  expectTrue(segmentsAction != nullptr, "find Segments action");

  const QList<QAction *> actions = toolBar->actions();
  const int outputSectionsIndex = actions.indexOf(outputSectionsAction);
  const int rulesIndex = actions.indexOf(rulesAction);
  const int inputSectionsIndex = actions.indexOf(inputSectionsAction);
  const int symbolsIndex = actions.indexOf(symbolsAction);
  const int inputAnalysisIndex = actions.indexOf(inputAnalysisAction);
  const int segmentsIndex = actions.indexOf(segmentsAction);
  if (hasOutputSections) {
    expectTrue(outputSectionsIndex >= 0, "Output Sections action index");
    expectTrue(rulesIndex >= 0, "Rules action index");
    expectTrue(inputSectionsIndex >= 0, "Input Sections action index");
  } else {
    expectTrue(outputSectionsIndex < 0, "Output Sections action absent index");
    expectTrue(rulesIndex < 0, "Rules action absent index");
    expectTrue(inputSectionsIndex >= 0, "Input Sections action index");
  }
  expectTrue(symbolsIndex >= 0, "Symbols action index");
  expectTrue(inputAnalysisIndex >= 0, "Input Analysis action index");
  expectTrue(segmentsIndex >= 0, "Segments action index");
  if (hasOutputSections) {
    expectTrue(outputSectionsIndex < symbolsIndex,
               "Output Sections action appears before Symbols action");
    expectTrue(rulesIndex < symbolsIndex,
               "Rules action appears before Symbols action");
    expectTrue(inputSectionsIndex < symbolsIndex,
               "Input Sections action appears before Symbols action");
    expectTrue(outputSectionsIndex < rulesIndex,
               "Output Sections action appears before Rules action");
    expectTrue(rulesIndex < inputSectionsIndex,
               "Rules action appears before Input Sections action");
    expectTrue(outputSectionsIndex < inputSectionsIndex,
               "Output Sections action appears before Input Sections action");
  } else {
    expectTrue(inputSectionsIndex < symbolsIndex,
               "Input Sections action appears before Symbols action");
  }
  expectTrue(symbolsIndex < inputAnalysisIndex,
             "Symbols action appears before Input Analysis action");
  expectTrue(inputAnalysisIndex < segmentsIndex,
             "Input Analysis action appears before Segments action");

  if (hasOutputSections) {
    std::cout << "Summary action order: Output Sections|Rules|Input "
                 "Sections|Symbols|Input Analysis|Segments\n";
    if (outputSectionsAction)
      outputSectionsAction->trigger();
    auto *outputSectionsWindow =
        summaryWindow.getOutputSectionWindowForTesting();
    expectTrue(outputSectionsWindow != nullptr,
               "launch Output Sections window");
    if (outputSectionsWindow) {
      expectTrue(outputSectionsWindow->validateWindow(),
                 "validate Output Sections window");
      std::cout << "Output Sections action launched\n";
    }
    if (rulesAction)
      rulesAction->trigger();
    auto *rulesWindow = summaryWindow.getRulesWindowForTesting();
    expectTrue(rulesWindow != nullptr, "launch Rules window");
    if (rulesWindow) {
      expectTrue(rulesWindow->validateWindow(), "validate Rules window");
      std::cout << "Rules action launched\n";
    }
  }

  if (inputSectionsAction)
    inputSectionsAction->trigger();
  auto *inputSectionsWindow = summaryWindow.getInputSectionWindowForTesting();
  expectTrue(inputSectionsWindow != nullptr, "launch Input Sections window");
  if (inputSectionsWindow) {
    expectTrue(inputSectionsWindow->validateWindow(),
               "validate Input Sections window");
    std::cout << "Input Sections action launched\n";
  }

  if (symbolsAction)
    symbolsAction->trigger();
  DMFX::SymbolsWindow *symbolsWindow =
      summaryWindow.getSymbolsWindowForTesting();
  expectTrue(symbolsWindow != nullptr, "launch Symbols window");
  if (symbolsWindow) {
    expectTrue(symbolsWindow->validateWindow(), "validate Symbols window");
    std::cout << "Symbols action launched\n";
  }

  if (inputAnalysisAction)
    inputAnalysisAction->trigger();
  DMFX::InputAnalysisWindow *inputAnalysisWindow =
      summaryWindow.getInputAnalysisWindowForTesting();
  expectTrue(inputAnalysisWindow != nullptr, "launch Input Analysis window");
  if (inputAnalysisWindow) {
    expectTrue(inputAnalysisWindow->validateWindow(),
               "validate Input Analysis window");
    std::cout << "Input Analysis action launched\n";
  }

  if (segmentsAction)
    segmentsAction->trigger();
  DMFX::SegmentsWindow *segmentsWindow =
      summaryWindow.getSegmentsWindowForTesting();
  expectTrue(segmentsWindow != nullptr, "launch Segments window");
  if (segmentsWindow) {
    std::cout << "Segments action launched\n";
  }

  DMFX::DMFXContext::deleteDefaultContext();
  if (Failures != 0)
    return 1;

  std::cout << "Summary launch probe passed\n";
  return 0;
}
