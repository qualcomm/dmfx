// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QApplication>
#include <QByteArray>
#include <QMainWindow>
#include <QStatusBar>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QWidget>
#include <dm/Charts/DMFXStatusBar.h>
#include <dm/Config/MapConfig.h>
#include <dm/Plugin/DMFXAppPlugin.h>
#include <dm/Plugin/DMFXAppPluginLoader.h>

#include <iostream>
#include <string>

using namespace DMFX;

namespace {
DMFXStatusBar *findStatusBar(QStatusBar *statusBar) {
  if (!statusBar || !statusBar->inherits("DMFX::DMFXStatusBar"))
    return nullptr;
  return static_cast<DMFXStatusBar *>(statusBar);
}

QMainWindow *buildWindowWithDMFXStatusBar() {
  auto *window = new QMainWindow();
  window->setWindowTitle("Scenario1 Window");
  DMFXStatusBar::enable(window, nullptr);

  auto *central = new QWidget(window);
  auto *layout = new QVBoxLayout(central);
  auto *table = new QTableWidget(1, 2, central);
  table->setObjectName("Scenario1Table");
  table->setItem(0, 0, new QTableWidgetItem("key"));
  table->setItem(0, 1, new QTableWidgetItem("value"));
  layout->addWidget(table);
  window->setCentralWidget(central);
  return window;
}

QMainWindow *buildWindowWithoutDMFXStatusBar() {
  auto *window = new QMainWindow();
  window->setWindowTitle("Scenario2 Window");
  return window;
}

QMainWindow *buildWindowWithTwoTables() {
  auto *window = new QMainWindow();
  window->setWindowTitle("Scenario3 Window");

  auto *central = new QWidget(window);
  auto *layout = new QVBoxLayout(central);

  auto *firstTable = new QTableWidget(1, 2, central);
  firstTable->setObjectName("FirstTable");
  firstTable->setItem(0, 0, new QTableWidgetItem("first_a"));
  firstTable->setItem(0, 1, new QTableWidgetItem("first_b"));

  auto *secondTable = new QTableWidget(1, 2, central);
  secondTable->setObjectName("SecondTable");
  secondTable->setItem(0, 0, new QTableWidgetItem("second_a"));
  secondTable->setItem(0, 1, new QTableWidgetItem("second_b"));

  layout->addWidget(firstTable);
  layout->addWidget(secondTable);
  window->setCentralWidget(central);
  return window;
}

void runScenario1ViewTitleAndDMFXStatusBar() {
  QMainWindow *window = buildWindowWithDMFXStatusBar();

  EXPECT_EQ("Scenario1 Window", DMFXAppPlugin::GetViewTitle(window))
      << "Scenario1: GetViewTitle initial";
  DMFXAppPlugin::SetViewTitle(window, "Scenario1 Renamed");
  EXPECT_EQ("Scenario1 Renamed", DMFXAppPlugin::GetViewTitle(window))
      << "Scenario1: GetViewTitle after SetViewTitle";

  DMFXAppPlugin::ShowStatusMessage(window, "Loaded",
                                   StatusMessageSeverity::Warning);
  auto *statusBar = findStatusBar(window->statusBar());
  EXPECT_NE(nullptr, statusBar) << "Scenario1: window has a DMFXStatusBar";
  if (statusBar) {
    EXPECT_EQ("Loaded", statusBar->statusMessage())
        << "Scenario1: DMFXStatusBar message after ShowStatusMessage";
    EXPECT_EQ(StatusMessageSeverity::Warning,
              statusBar->statusMessageSeverity())
        << "Scenario1: DMFXStatusBar severity after ShowStatusMessage";
  }

  DMFXAppPlugin::ClearStatusMessage(window);
  if (statusBar)
    EXPECT_TRUE(statusBar->statusMessage().isEmpty())
        << "Scenario1: DMFXStatusBar message cleared";

  std::cout << "Scenario1: title="
            << DMFXAppPlugin::GetViewTitle(window).toStdString() << "\n";
  delete window;
}

void runScenario2FallbackStatusBar() {
  QMainWindow *window = buildWindowWithoutDMFXStatusBar();

  DMFXAppPlugin::ShowStatusMessage(window, "Fallback message",
                                   StatusMessageSeverity::Error);
  auto *dmfxBar = findStatusBar(window->statusBar());
  EXPECT_EQ(nullptr, dmfxBar)
      << "Scenario2: window does not have a DMFXStatusBar";
  EXPECT_EQ("Fallback message", window->statusBar()->currentMessage())
      << "Scenario2: plain QStatusBar message after ShowStatusMessage";

  DMFXAppPlugin::ClearStatusMessage(window);
  EXPECT_TRUE(window->statusBar()->currentMessage().isEmpty())
      << "Scenario2: plain QStatusBar message cleared";

  std::cout << "Scenario2: status="
            << window->statusBar()->currentMessage().toStdString() << "\n";
  delete window;
}

void runScenario3MultiTableOperations() {
  QMainWindow *window = buildWindowWithTwoTables();

  EXPECT_EQ("first_a",
            DMFXAppPlugin::GetTableCellText(window, 0, 0, "FirstTable"))
      << "Scenario3: initial FirstTable[0][0]";
  EXPECT_EQ("second_a",
            DMFXAppPlugin::GetTableCellText(window, 0, 0, "SecondTable"))
      << "Scenario3: initial SecondTable[0][0]";
  EXPECT_EQ("first_a", DMFXAppPlugin::GetTableCellText(window, 0, 0))
      << "Scenario3: default table resolves to first table";

  const int newRow = DMFXAppPlugin::AddTableRow(
      window, {"second_c", "second_d"}, "SecondTable");
  EXPECT_EQ(1, newRow) << "Scenario3: AddTableRow returns appended row index";
  EXPECT_EQ("second_c",
            DMFXAppPlugin::GetTableCellText(window, 1, 0, "SecondTable"))
      << "Scenario3: SecondTable row added at column 0";
  EXPECT_EQ("second_d",
            DMFXAppPlugin::GetTableCellText(window, 1, 1, "SecondTable"))
      << "Scenario3: SecondTable row added at column 1";

  EXPECT_TRUE(DMFXAppPlugin::SetTableCellText(window, 1, 1, "second_d_updated",
                                              "SecondTable"))
      << "Scenario3: SetTableCellText succeeds";
  EXPECT_EQ("second_d_updated",
            DMFXAppPlugin::GetTableCellText(window, 1, 1, "SecondTable"))
      << "Scenario3: SetTableCellText updated value";

  EXPECT_TRUE(DMFXAppPlugin::RemoveTableRow(window, 1, "SecondTable"))
      << "Scenario3: RemoveTableRow succeeds";
  EXPECT_FALSE(DMFXAppPlugin::RemoveTableRow(window, 5, "SecondTable"))
      << "Scenario3: RemoveTableRow fails for out-of-range row";

  EXPECT_TRUE(
      DMFXAppPlugin::GetTableCellText(window, 0, 0, "NoSuchTable").isEmpty())
      << "Scenario3: unknown table name yields empty cell text";
  EXPECT_FALSE(
      DMFXAppPlugin::SetTableCellText(window, 0, 0, "x", "NoSuchTable"))
      << "Scenario3: unknown table name fails SetTableCellText";

  std::cout << "Scenario3: FirstTable[0][0]="
            << DMFXAppPlugin::GetTableCellText(window, 0, 0, "FirstTable")
                   .toStdString()
            << " SecondTable[0][0]="
            << DMFXAppPlugin::GetTableCellText(window, 0, 0, "SecondTable")
                   .toStdString()
            << "\n";
  delete window;
}

void runScenario4RealPlugin(const QString &pluginPath) {
  DMFXAppPluginLoader loader;
  if (!loader.loadPlugins(pluginPath)) {
    for (const QString &error : loader.errors())
      std::cerr << error.toStdString() << "\n";
    EXPECT_TRUE(false) << "Scenario4: loadPlugins succeeds";
    return;
  }

  const std::vector<DMFXAppPlugin *> plugins = loader.plugins();
  EXPECT_EQ(1, static_cast<int>(plugins.size()))
      << "Scenario4: exactly one plugin loaded";
  if (plugins.empty())
    return;

  MapConfig config;
  QWidget *view = plugins.front()->CreateView(&config, nullptr);
  EXPECT_NE(nullptr, view) << "Scenario4: CreateView returns a widget";
  if (!view)
    return;

  EXPECT_EQ("My Api Test Plugin", DMFXAppPlugin::GetViewTitle(view))
      << "Scenario4: plugin view initial title";
  DMFXAppPlugin::SetViewTitle(view, "My Api Test Plugin Renamed");
  EXPECT_EQ("My Api Test Plugin Renamed", DMFXAppPlugin::GetViewTitle(view))
      << "Scenario4: plugin view title after SetViewTitle";

  DMFXAppPlugin::ShowStatusMessage(view, "Plugin ready",
                                   StatusMessageSeverity::Info);
  auto *window = qobject_cast<QMainWindow *>(view);
  auto *statusBar = window ? findStatusBar(window->statusBar()) : nullptr;
  EXPECT_NE(nullptr, statusBar)
      << "Scenario4: plugin window has a DMFXStatusBar";
  if (statusBar)
    EXPECT_EQ("Plugin ready", statusBar->statusMessage())
        << "Scenario4: plugin status message after ShowStatusMessage";

  EXPECT_EQ("feature_a",
            DMFXAppPlugin::GetTableCellText(view, 0, 0, "ApiTestTable"))
      << "Scenario4: plugin table initial cell";
  const int newRow = DMFXAppPlugin::AddTableRow(view, {"feature_c", "enabled"});
  EXPECT_EQ(2, newRow) << "Scenario4: AddTableRow appends to plugin table";
  EXPECT_EQ("feature_c",
            DMFXAppPlugin::GetTableCellText(view, 2, 0, "ApiTestTable"))
      << "Scenario4: added row visible in plugin table";

  EXPECT_TRUE(DMFXAppPlugin::RemoveTableRow(view, 0, "ApiTestTable"))
      << "Scenario4: RemoveTableRow on plugin table succeeds";
  EXPECT_EQ("feature_b",
            DMFXAppPlugin::GetTableCellText(view, 0, 0, "ApiTestTable"))
      << "Scenario4: plugin table shifted after RemoveTableRow";

  std::cout << "Scenario4: title="
            << DMFXAppPlugin::GetViewTitle(view).toStdString() << " status="
            << (statusBar ? statusBar->statusMessage().toStdString()
                          : std::string("<none>"))
            << "\n";

  delete view;
}

} // namespace

TEST(AppPluginAPI, RegistersViewsAndPropagatesCallbacks) {
  const int argc = DMFXTest::argumentCount();
  char **argv = DMFXTest::arguments();
  if (argc < 2) {
    std::cerr << "usage: dmfx-app-plugin-api-probe <plugin-path>\n";
    FAIL() << "Invalid probe arguments";
  }

  runScenario1ViewTitleAndDMFXStatusBar();
  runScenario2FallbackStatusBar();
  runScenario3MultiTableOperations();
  runScenario4RealPlugin(QString::fromLocal8Bit(argv[1]));

  if (testing::Test::HasFailure())
    return;

  std::cout << "DMFX app plugin API probe passed\n";
}
