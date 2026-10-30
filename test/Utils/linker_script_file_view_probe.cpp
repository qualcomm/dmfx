// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QAction>
#include <QApplication>
#include <QByteArray>
#include <QCheckBox>
#include <QDockWidget>
#include <QFileInfo>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QToolBar>
#include <QTreeWidget>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/LinkerScriptFileWindow.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/SummaryWindow.h>

#include <algorithm>
#include <iostream>
#include <string>

namespace {
QAction *findAction(QToolBar &toolBar, const QString &objectName) {
  for (QAction *action : toolBar.actions()) {
    if (action && action->objectName() == objectName)
      return action;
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

QToolBar *findOutputSectionToolbar(QWidget &window) {
  for (QToolBar *toolBar : window.findChildren<QToolBar *>()) {
    if (toolBar &&
        toolBar->windowTitle() == QStringLiteral("OutputSectionToolBar"))
      return toolBar;
  }
  return nullptr;
}

QToolBar *findLinkerScriptToolbar(QWidget &window) {
  return window.findChild<QToolBar *>(
      QStringLiteral("LinkerScriptFileToolBar"));
}

bool treeContainsFile(const QString &tree, const QString &fileName) {
  const QStringList lines = tree.split(QLatin1Char('\n'));
  for (const QString &line : lines) {
    if (line.trimmed() == fileName)
      return true;
  }
  return false;
}

} // namespace

TEST(LinkerScriptFiles, DisplaysFoundAndMissingScriptContents) {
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
  QAction *linkerScriptAction =
      summaryToolbar ? findAction(*summaryToolbar,
                                  QStringLiteral("LinkerScriptFileAction"))
                     : nullptr;
  EXPECT_NE(nullptr, linkerScriptAction)
      << "find linker script action on summary toolbar";

  QAction *outputSectionsAction =
      summaryToolbar
          ? findAction(*summaryToolbar, QStringLiteral("OutputSectionsAction"))
          : nullptr;
  if (outputSectionsAction)
    outputSectionsAction->trigger();
  auto *outputSectionWindow = summaryWindow.getOutputSectionWindowForTesting();
  EXPECT_NE(nullptr, outputSectionWindow) << "launch output sections view";
  if (outputSectionWindow) {
    QToolBar *outputToolbar = findOutputSectionToolbar(*outputSectionWindow);
    EXPECT_NE(nullptr, outputToolbar) << "find output sections toolbar";
    if (outputToolbar)
      EXPECT_EQ(nullptr, findAction(*outputToolbar,
                                    QStringLiteral("LinkerScriptFileAction")))
          << "linker script action removed from output sections toolbar";
  }

  if (linkerScriptAction)
    linkerScriptAction->trigger();

  DMFX::LinkerScriptFileWindow *window =
      summaryWindow.getLinkerScriptFileWindowForTesting();
  EXPECT_NE(nullptr, window) << "launch Linker Script File window";
  if (!window) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  EXPECT_TRUE(window->validateWindow()) << "validate Linker Script File window";
  EXPECT_TRUE(
      window->windowTitle().endsWith(QStringLiteral("Linker Script File")))
      << "Linker Script File window title";
  EXPECT_TRUE(window->contentsViewIsReadOnlyForTesting())
      << "linker script contents editor is read-only";
  EXPECT_TRUE(
      window->centralWidget()->styleSheet().contains(QStringLiteral("#232629")))
      << "linker script view uses dark stylesheet";
  EXPECT_NE(nullptr, window->findChild<QTextEdit *>(
                         QStringLiteral("LinkerScriptFileContents")))
      << "find linker script contents editor";

  QToolBar *linkerScriptToolbar = findLinkerScriptToolbar(*window);
  EXPECT_NE(nullptr, linkerScriptToolbar) << "find linker script toolbar";
  QAction *scratchPadAction =
      linkerScriptToolbar
          ? findAction(*linkerScriptToolbar, QStringLiteral("ScratchPadAction"))
          : nullptr;
  EXPECT_NE(nullptr, scratchPadAction)
      << "find Scratchpad action on linker script toolbar";
  if (scratchPadAction) {
    scratchPadAction->trigger();
    app.processEvents();
  }
  auto *scratchPadDock =
      window->findChild<QDockWidget *>(QStringLiteral("ScratchPadDockWidget"));
  EXPECT_NE(nullptr, scratchPadDock) << "find linker script Scratchpad dock";
  EXPECT_TRUE(scratchPadDock && scratchPadDock->isVisible())
      << "show linker script Scratchpad dock";

  auto *searchInput =
      window->findChild<QLineEdit *>(QStringLiteral("LinkerScriptSearchInput"));
  auto *regexCheckbox = window->findChild<QCheckBox *>(
      QStringLiteral("LinkerScriptRegexCheckbox"));
  auto *searchButton = window->findChild<QPushButton *>(
      QStringLiteral("LinkerScriptSearchButton"));
  auto *resetButton = window->findChild<QPushButton *>(
      QStringLiteral("LinkerScriptResetButton"));
  auto *contentsView = window->findChild<QTextEdit *>(
      QStringLiteral("LinkerScriptFileContents"));
  EXPECT_NE(nullptr, searchInput) << "find linker script search input";
  EXPECT_NE(nullptr, regexCheckbox) << "find linker script Wildcard checkbox";
  EXPECT_TRUE(regexCheckbox &&
              regexCheckbox->text() == QStringLiteral("Wildcard"))
      << "linker script Wildcard checkbox label";
  EXPECT_NE(nullptr, searchButton) << "find linker script Search button";
  EXPECT_NE(nullptr, resetButton) << "find linker script Reset button";

  const QString tree = window->dumpTreeForTesting();
  EXPECT_FALSE(tree.isEmpty()) << "linker script tree is populated";
  EXPECT_TRUE(tree.contains(QStringLiteral("script.t")))
      << "tree contains root linker script";
  EXPECT_EQ(
      QStringLiteral(
          "script.t\n  a.t\n    b.t\n      c.t\n      d.t\n    e.t\n  f.t"),
      tree.trimmed())
      << "include hierarchy";
  for (const auto &file : mapData.getLinkerScriptFileVector()) {
    EXPECT_TRUE(treeContainsFile(
        tree, QFileInfo(QString::fromStdString(file.file_path)).fileName()))
        << ("tree contains " + QFileInfo(QString::fromStdString(file.file_path))
                                   .fileName()
                                   .toStdString());
  }

  const auto &files = mapData.getLinkerScriptFileVector();
  EXPECT_TRUE(files.size() >= 2) << "map contains included linker scripts";
  const auto rootFile =
      std::find_if(files.begin(), files.end(), [](const auto &file) {
        return QFileInfo(QString::fromStdString(file.file_path)).fileName() ==
               QStringLiteral("script.t");
      });
  if (rootFile != files.end()) {
    const QString filePath = QString::fromStdString(rootFile->file_path);
    EXPECT_TRUE(window->clickTreePathForTesting(filePath))
        << "click root linker script path";
    EXPECT_EQ(QString::fromStdString(rootFile->file_contents),
              window->displayedContentsForTesting())
        << "root linker script contents";

    if (searchInput && regexCheckbox && searchButton && resetButton &&
        contentsView) {
      regexCheckbox->setChecked(false);
      searchInput->setText(QStringLiteral("include"));
      searchButton->click();
      EXPECT_EQ(2, contentsView->extraSelections().size())
          << "plain linker script search highlights all matches";

      regexCheckbox->setChecked(true);
      searchInput->setText(QStringLiteral("*align*"));
      searchButton->click();
      EXPECT_TRUE(contentsView->extraSelections().isEmpty())
          << "glob regex search is case-sensitive";

      searchInput->setText(QStringLiteral("*ALIGN*"));
      searchButton->click();
      EXPECT_EQ(1, contentsView->extraSelections().size())
          << "glob regex search finds ALIGN within linker script line";
      EXPECT_TRUE(contentsView->extraSelections()
                      .constFirst()
                      .cursor.selectedText()
                      .contains(QStringLiteral("ALIGN")))
          << "glob regex search highlights the ALIGN match";

      searchInput->setText(QStringLiteral("*INCLUDE*"));
      searchButton->click();
      EXPECT_EQ(2, contentsView->extraSelections().size())
          << "glob regex search highlights all matching lines";

      resetButton->click();
      EXPECT_TRUE(contentsView->extraSelections().isEmpty())
          << "Reset clears linker script search highlights";
      EXPECT_EQ(QStringLiteral("*INCLUDE*"), searchInput->text())
          << "Reset preserves linker script search text";

      regexCheckbox->setChecked(false);
      searchInput->clear();
      searchButton->click();
      EXPECT_TRUE(contentsView->extraSelections().isEmpty())
          << "empty search clears linker script highlights";
    }
  }

  for (const auto &file : files) {
    const QString filePath = QString::fromStdString(file.file_path);
    EXPECT_TRUE(window->clickTreePathForTesting(filePath))
        << "click linker script file path";
    EXPECT_EQ(QString::fromStdString(file.file_contents),
              window->displayedContentsForTesting())
        << ("display contents for " +
            QFileInfo(filePath).fileName().toStdString());
  }

  DMFX::DMFXContext::deleteDefaultContext();
  if (testing::Test::HasFailure())
    return;

  std::cout << "Linker script tree and file contents verified\n";
  std::cout << "Linker Script File view probe passed\n";
}
