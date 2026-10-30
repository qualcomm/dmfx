// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QKeyEvent>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSizePolicy>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>

#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/DiffWindow.h>
#include <dm/Layout/ELFDiffWindow.h>
#include <dm/Layout/InputAnalysisWindow.h>
#include <dm/Layout/InputSectionWindow.h>
#include <dm/Layout/LinkerScriptFileWindow.h>
#include <dm/Layout/OutputSectionHelp.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/RulesWindow.h>
#include <dm/Layout/ScratchPad.h>
#include <dm/Layout/SearchWindow.h>
#include <dm/Layout/SegmentsWindow.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Layout/SymbolsWindow.h>
#include <dm/Layout/ViewHelp.h>

#include <functional>
#include <iostream>

namespace {

void checkHelpDialog(QWidget &window, DMFX::ViewHelpKind kind,
                     const std::function<void()> &click) {
  bool inspected = false;
  QTimer inspection;
  inspection.setSingleShot(true);
  QObject::connect(&inspection, &QTimer::timeout, &window, [&]() {
    auto *dialog = window.findChild<QDialog *>("ViewHelpDialog");
    EXPECT_NE(nullptr, dialog);
    if (!dialog)
      return;
    inspected = true;
    EXPECT_TRUE(dialog->isVisible());
    EXPECT_EQ(&window, dialog->parentWidget());
    auto *content = dialog->findChild<QPlainTextEdit *>("ViewHelpText");
    EXPECT_NE(nullptr, content);
    if (content) {
      EXPECT_TRUE(content->isReadOnly());
      EXPECT_EQ(DMFX::getViewHelpText(kind), content->toPlainText());
      EXPECT_TRUE(content->toPlainText().contains("Usage"));
      EXPECT_TRUE(content->toPlainText().contains("F1"));
    }
    auto *buttons = dialog->findChild<QDialogButtonBox *>();
    EXPECT_NE(nullptr, buttons);
    if (buttons && buttons->button(QDialogButtonBox::Close))
      buttons->button(QDialogButtonBox::Close)->click();
    else
      dialog->reject();
  });
  inspection.start(0);
  click();
  QApplication::processEvents();
  EXPECT_TRUE(inspected);
  EXPECT_EQ(nullptr, window.findChild<QDialog *>("ViewHelpDialog"));
}

void checkHelpAction(QWidget &window, DMFX::ViewHelpKind kind) {
  auto *action = window.findChild<QAction *>("ViewHelpAction");
  ASSERT_NE(nullptr, action);
  EXPECT_EQ(QKeySequence(Qt::Key_F1), action->shortcut());
  EXPECT_EQ(Qt::WindowShortcut, action->shortcutContext());
  EXPECT_TRUE(window.actions().contains(action));
  QToolButton *button = nullptr;
  for (auto *toolbar : window.findChildren<QToolBar *>())
    if (auto *candidate =
            qobject_cast<QToolButton *>(toolbar->widgetForAction(action)))
      button = candidate;
  ASSERT_NE(nullptr, button);
  checkHelpDialog(window, kind, [button]() { button->click(); });
  checkHelpDialog(window, kind, [action]() { action->trigger(); });
}

void checkHelpAlignment(QWidget &window, const QString &toolbarName) {
  auto *toolbar = window.findChild<QToolBar *>(toolbarName);
  auto *help = window.findChild<QAction *>("ViewHelpAction");
  ASSERT_NE(nullptr, toolbar);
  ASSERT_NE(nullptr, help);
  const auto actions = toolbar->actions();
  ASSERT_GE(actions.size(), 2);
  EXPECT_EQ(help, actions.last());
  auto *spacer = toolbar->widgetForAction(actions[actions.size() - 2]);
  ASSERT_NE(nullptr, spacer);
  EXPECT_EQ(QSizePolicy::Expanding, spacer->sizePolicy().horizontalPolicy());
  auto *button = toolbar->widgetForAction(help);
  ASSERT_NE(nullptr, button);
  for (const int width : {1000, 1400}) {
    window.resize(width, 600);
    window.show();
    QApplication::processEvents();
    EXPECT_GT(button->geometry().left(), toolbar->width() / 2);
    EXPECT_LE(toolbar->rect().right() - button->geometry().right(), 16);
  }
}

} // namespace

TEST(ViewHelp, CoversEveryBuiltInView) {
  for (auto kind :
       {DMFX::ViewHelpKind::Summary, DMFX::ViewHelpKind::OutputSections,
        DMFX::ViewHelpKind::InputSections, DMFX::ViewHelpKind::Symbols,
        DMFX::ViewHelpKind::InputAnalysis, DMFX::ViewHelpKind::Rules,
        DMFX::ViewHelpKind::Segments, DMFX::ViewHelpKind::LinkerScripts,
        DMFX::ViewHelpKind::Search, DMFX::ViewHelpKind::Diff,
        DMFX::ViewHelpKind::ELFDiff, DMFX::ViewHelpKind::ScratchPad}) {
    const auto text = DMFX::getViewHelpText(kind);
    EXPECT_TRUE(text.startsWith("DMFX - "));
    EXPECT_TRUE(text.contains("Overview"));
    EXPECT_TRUE(text.contains("Usage"));
    EXPECT_TRUE(text.contains("Common controls"));
  }
  EXPECT_TRUE(DMFX::getViewHelpText(DMFX::ViewHelpKind::Summary)
                  .contains("Debug is hidden initially"));
  EXPECT_TRUE(DMFX::getViewHelpText(DMFX::ViewHelpKind::Summary)
                  .contains("input-only relocatable"));
  EXPECT_TRUE(DMFX::getViewHelpText(DMFX::ViewHelpKind::Rules)
                  .contains("Internal-LinkerScript"));
  EXPECT_TRUE(DMFX::getViewHelpText(DMFX::ViewHelpKind::Search)
                  .contains("not regular-expression syntax"));
  DMFX::OutputSectionHelp outputHelp;
  EXPECT_EQ(
      DMFX::getViewHelpText(DMFX::ViewHelpKind::OutputSections).toStdString(),
      outputHelp.getHelpText());
  EXPECT_EQ(nullptr, DMFX::addViewHelpAction(nullptr, nullptr,
                                             DMFX::ViewHelpKind::Summary));
}

TEST(ViewHelp, ToolbarClicksOpenViewSpecificContent) {
  ASSERT_EQ(2, DMFXTest::argumentCount());
  DMFX::MapConfig config;
  config.setMapFileName(DMFXTest::arguments()[1]);
  DMFX::MapData mapData(&config);
  ASSERT_EQ(0, mapData.readBinaryMap());
  DMFX::DMFXInfo info;

  {
    DMFX::SummaryWindow summary(&config, &info, &mapData, {});
    checkHelpAction(summary, DMFX::ViewHelpKind::Summary);
    summary.show();
    summary.activateWindow();
    summary.setFocus();
    QApplication::processEvents();
    checkHelpDialog(summary, DMFX::ViewHelpKind::Summary, [&]() {
      QKeyEvent keyPress(QEvent::KeyPress, Qt::Key_F1, Qt::NoModifier);
      QApplication::sendEvent(&summary, &keyPress);
    });
    DMFX::OutputSectionWindow outputs(&config, &info, &mapData);
    checkHelpAction(outputs, DMFX::ViewHelpKind::OutputSections);
    checkHelpDialog(outputs, DMFX::ViewHelpKind::OutputSections,
                    [&]() { outputs.showHelp(); });
    DMFX::InputSectionWindow inputs(&config, &info, &mapData);
    checkHelpAction(inputs, DMFX::ViewHelpKind::InputSections);
    DMFX::SymbolsWindow symbols(&config, &info, &mapData);
    checkHelpAction(symbols, DMFX::ViewHelpKind::Symbols);
    DMFX::InputAnalysisWindow analysis(&config, &info, &mapData);
    checkHelpAction(analysis, DMFX::ViewHelpKind::InputAnalysis);
    DMFX::RulesWindow rules(&config, &info, &mapData);
    checkHelpAction(rules, DMFX::ViewHelpKind::Rules);
    DMFX::SegmentsWindow segments(&config, &info, &mapData);
    checkHelpAction(segments, DMFX::ViewHelpKind::Segments);
    DMFX::LinkerScriptFileWindow scripts(&config, &info, &mapData);
    checkHelpAction(scripts, DMFX::ViewHelpKind::LinkerScripts);
    DMFX::SearchWindow search(&config, &info, &mapData);
    checkHelpAction(search, DMFX::ViewHelpKind::Search);
    DMFX::DiffWindow diff(&config, &config, &info, &mapData, &mapData);
    checkHelpAction(diff, DMFX::ViewHelpKind::Diff);
    checkHelpAlignment(diff, QStringLiteral("DiffToolBar"));
    DMFX::ELFDiffWindow elfDiff(&config, &config, &info, &mapData, &mapData);
    checkHelpAction(elfDiff, DMFX::ViewHelpKind::ELFDiff);
    checkHelpAlignment(elfDiff, QStringLiteral("ELFDiffToolBar"));
    DMFX::showScratchPadDock(&summary);
    auto *scratchHelp =
        summary.findChild<QPushButton *>("ScratchPadHelpButton");
    ASSERT_NE(nullptr, scratchHelp);
    checkHelpDialog(summary, DMFX::ViewHelpKind::ScratchPad,
                    [scratchHelp]() { scratchHelp->click(); });
  }
  DMFX::DMFXContext::deleteDefaultContext();
  if (!testing::Test::HasFailure())
    std::cout << "View help probe passed\n";
}
