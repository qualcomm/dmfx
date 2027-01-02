// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include "CommandLineDriver.h"

#include <QAction>
#include <QApplication>
#include <QByteArray>
#include <QLabel>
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

  EXPECT_EQ(static_cast<int>(expected.size()), view.rowCount())
      << "Map Info row count";
  for (const auto &[expectedField, expectedValue] : expected) {
    bool found = false;
    for (int row = 0; row < view.rowCount(); ++row) {
      const QTableWidgetItem *field = view.item(row, 0);
      if (!field || field->text() != expectedField)
        continue;
      const QTableWidgetItem *value = view.item(row, 1);
      EXPECT_TRUE(value && value->text() == expectedValue)
          << ("Map Info value for " + expectedField.toStdString());
      found = true;
      break;
    }
    EXPECT_TRUE(found) << ("Map Info field " + expectedField.toStdString());
  }
}

void expectEmptyViewNotice(const DMFX::SummaryWindow &window,
                           const char *viewName) {
  const auto *notification =
      window.findChild<QLabel *>(QStringLiteral("DMFXEmptyViewNotification"));
  ASSERT_NE(nullptr, notification) << "find notification";
  EXPECT_EQ(QStringLiteral("The %1 view has no data to show.")
                .arg(QString::fromLatin1(viewName)),
            notification->text());
  std::cout << viewName << " view reported as empty\n";
}

} // namespace

TEST(SummaryLaunch, ParsesInputsAndLaunchesRelatedViews) {
  auto &app = *static_cast<QApplication *>(QCoreApplication::instance());
  DMFX::CommandLine::Driver driver(app);
  const auto options = driver.parseCommandLineOptions();
  EXPECT_TRUE(options.has_value()) << "parse command line";
  if (!options)
    FAIL() << "Cannot continue this scenario";

  EXPECT_TRUE(options->hasSingleInput()) << "single input provided";
  EXPECT_TRUE(options->isSummaryMode()) << "default launch mode is summary";
  std::cout << "Launch mode: Summary\n";

  DMFX::MapConfig config;
  EXPECT_TRUE(options->configureSingleInput(config))
      << "configure single input";

  DMFX::MapData mapData(&config);
  EXPECT_EQ(0, mapData.readBinaryMap()) << "readBinaryMap";

  DMFX::DMFXInfo dInfo;
  DMFX::SummaryWindow summaryWindow(&config, &dInfo, &mapData, {}, nullptr);
  EXPECT_TRUE(summaryWindow.validateWindow()) << "validate summary window";

  auto *mapInfoTable = summaryWindow.findChild<DMFX::MapInfoTableView *>();
  EXPECT_NE(nullptr, mapInfoTable) << "find Map Info table";
  if (mapInfoTable)
    expectMapHeaderFields(*mapInfoTable, mapData.getMapFile().header);

  QToolBar *toolBar = findSummaryToolbar(summaryWindow);
  EXPECT_NE(nullptr, toolBar) << "find summary toolbar";
  if (!toolBar) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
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
  EXPECT_NE(nullptr, quitAction) << "find Summary Quit action";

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
  EXPECT_TRUE(quitConfirmationShown)
      << "Summary Quit shows confirmation dialog";

  const bool hasOutputSections = mapData.hasOutputSections();
  EXPECT_EQ(hasOutputSections, summaryWindow.hasOutputSections())
      << "Summary window matches model output section state";
  if (hasOutputSections) {
    EXPECT_NE(nullptr, outputSectionsAction) << "find Output Sections action";
    EXPECT_NE(nullptr, rulesAction) << "find Rules action";
  } else {
    EXPECT_EQ(nullptr, outputSectionsAction)
        << "hide Output Sections action without output sections";
    EXPECT_EQ(nullptr, rulesAction)
        << "hide Rules action without output sections";
  }
  EXPECT_NE(nullptr, inputSectionsAction) << "find Input Sections action";
  EXPECT_NE(nullptr, symbolsAction) << "find Symbols action";
  EXPECT_NE(nullptr, inputAnalysisAction) << "find Input Analysis action";
  EXPECT_NE(nullptr, segmentsAction) << "find Segments action";

  const QList<QAction *> actions = toolBar->actions();
  const int outputSectionsIndex = actions.indexOf(outputSectionsAction);
  const int rulesIndex = actions.indexOf(rulesAction);
  const int inputSectionsIndex = actions.indexOf(inputSectionsAction);
  const int symbolsIndex = actions.indexOf(symbolsAction);
  const int inputAnalysisIndex = actions.indexOf(inputAnalysisAction);
  const int segmentsIndex = actions.indexOf(segmentsAction);
  if (hasOutputSections) {
    EXPECT_TRUE(outputSectionsIndex >= 0) << "Output Sections action index";
    EXPECT_TRUE(rulesIndex >= 0) << "Rules action index";
    EXPECT_TRUE(inputSectionsIndex >= 0) << "Input Sections action index";
  } else {
    EXPECT_TRUE(outputSectionsIndex < 0)
        << "Output Sections action absent index";
    EXPECT_TRUE(rulesIndex < 0) << "Rules action absent index";
    EXPECT_TRUE(inputSectionsIndex >= 0) << "Input Sections action index";
  }
  EXPECT_TRUE(symbolsIndex >= 0) << "Symbols action index";
  EXPECT_TRUE(inputAnalysisIndex >= 0) << "Input Analysis action index";
  EXPECT_TRUE(segmentsIndex >= 0) << "Segments action index";
  if (hasOutputSections) {
    EXPECT_TRUE(outputSectionsIndex < symbolsIndex)
        << "Output Sections action appears before Symbols action";
    EXPECT_TRUE(rulesIndex < symbolsIndex)
        << "Rules action appears before Symbols action";
    EXPECT_TRUE(inputSectionsIndex < symbolsIndex)
        << "Input Sections action appears before Symbols action";
    EXPECT_TRUE(outputSectionsIndex < rulesIndex)
        << "Output Sections action appears before Rules action";
    EXPECT_TRUE(rulesIndex < inputSectionsIndex)
        << "Rules action appears before Input Sections action";
    EXPECT_TRUE(outputSectionsIndex < inputSectionsIndex)
        << "Output Sections action appears before Input Sections action";
  } else {
    EXPECT_TRUE(inputSectionsIndex < symbolsIndex)
        << "Input Sections action appears before Symbols action";
  }
  EXPECT_TRUE(symbolsIndex < inputAnalysisIndex)
      << "Symbols action appears before Input Analysis action";
  EXPECT_TRUE(inputAnalysisIndex < segmentsIndex)
      << "Input Analysis action appears before Segments action";

  if (hasOutputSections) {
    std::cout << "Summary action order: Output Sections|Rules|Input "
                 "Sections|Symbols|Input Analysis|Segments\n";
    if (outputSectionsAction)
      outputSectionsAction->trigger();
    auto *outputSectionsWindow =
        summaryWindow.getOutputSectionWindowForTesting();
    EXPECT_NE(nullptr, outputSectionsWindow) << "launch Output Sections window";
    if (outputSectionsWindow) {
      EXPECT_TRUE(outputSectionsWindow->validateWindow())
          << "validate Output Sections window";
      std::cout << "Output Sections action launched\n";
    }
    if (rulesAction)
      rulesAction->trigger();
    auto *rulesWindow = summaryWindow.getRulesWindowForTesting();
    if (mapData.getRuleVector().empty()) {
      EXPECT_EQ(nullptr, rulesWindow) << "do not open empty Rules window";
      expectEmptyViewNotice(summaryWindow, "Rules");
    } else {
      EXPECT_NE(nullptr, rulesWindow) << "launch Rules window";
    }
    if (rulesWindow) {
      EXPECT_TRUE(rulesWindow->validateWindow()) << "validate Rules window";
      std::cout << "Rules action launched\n";
    }
  }

  if (inputSectionsAction)
    inputSectionsAction->trigger();
  auto *inputSectionsWindow = summaryWindow.getInputSectionWindowForTesting();
  EXPECT_NE(nullptr, inputSectionsWindow) << "launch Input Sections window";
  if (inputSectionsWindow) {
    EXPECT_TRUE(inputSectionsWindow->validateWindow())
        << "validate Input Sections window";
    std::cout << "Input Sections action launched\n";
  }

  if (symbolsAction)
    symbolsAction->trigger();
  DMFX::SymbolsWindow *symbolsWindow =
      summaryWindow.getSymbolsWindowForTesting();
  EXPECT_NE(nullptr, symbolsWindow) << "launch Symbols window";
  if (symbolsWindow) {
    EXPECT_TRUE(symbolsWindow->validateWindow()) << "validate Symbols window";
    std::cout << "Symbols action launched\n";
  }

  if (inputAnalysisAction)
    inputAnalysisAction->trigger();
  DMFX::InputAnalysisWindow *inputAnalysisWindow =
      summaryWindow.getInputAnalysisWindowForTesting();
  EXPECT_NE(nullptr, inputAnalysisWindow) << "launch Input Analysis window";
  if (inputAnalysisWindow) {
    EXPECT_TRUE(inputAnalysisWindow->validateWindow())
        << "validate Input Analysis window";
    std::cout << "Input Analysis action launched\n";
  }

  if (segmentsAction)
    segmentsAction->trigger();
  DMFX::SegmentsWindow *segmentsWindow =
      summaryWindow.getSegmentsWindowForTesting();
  if (mapData.getSegmentVector().empty()) {
    EXPECT_EQ(nullptr, segmentsWindow) << "do not open empty Segments window";
    expectEmptyViewNotice(summaryWindow, "Segments");
  } else {
    EXPECT_NE(nullptr, segmentsWindow) << "launch Segments window";
  }
  if (segmentsWindow) {
    std::cout << "Segments action launched\n";
  }

  DMFX::DMFXContext::deleteDefaultContext();
  if (testing::Test::HasFailure())
    return;

  std::cout << "Summary launch probe passed\n";
}
