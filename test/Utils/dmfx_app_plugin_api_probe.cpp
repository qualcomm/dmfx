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
int Failures = 0;

void expectTrue(bool condition, const std::string &what) {
  if (condition)
    return;
  std::cerr << "FAIL: " << what << "\n";
  ++Failures;
}

void expectEqual(const QString &actual, const QString &expected,
                 const std::string &what) {
  if (actual == expected)
    return;
  std::cerr << "FAIL: " << what << " expected \"" << expected.toStdString()
            << "\" got \"" << actual.toStdString() << "\"\n";
  ++Failures;
}

void expectEqual(int actual, int expected, const std::string &what) {
  if (actual == expected)
    return;
  std::cerr << "FAIL: " << what << " expected " << expected << " got " << actual
            << "\n";
  ++Failures;
}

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

  expectEqual(DMFXAppPlugin::GetViewTitle(window), "Scenario1 Window",
              "Scenario1: GetViewTitle initial");
  DMFXAppPlugin::SetViewTitle(window, "Scenario1 Renamed");
  expectEqual(DMFXAppPlugin::GetViewTitle(window), "Scenario1 Renamed",
              "Scenario1: GetViewTitle after SetViewTitle");

  DMFXAppPlugin::ShowStatusMessage(window, "Loaded",
                                   StatusMessageSeverity::Warning);
  auto *statusBar = findStatusBar(window->statusBar());
  expectTrue(statusBar != nullptr, "Scenario1: window has a DMFXStatusBar");
  if (statusBar) {
    expectEqual(statusBar->statusMessage(), "Loaded",
                "Scenario1: DMFXStatusBar message after ShowStatusMessage");
    expectTrue(statusBar->statusMessageSeverity() ==
                   StatusMessageSeverity::Warning,
               "Scenario1: DMFXStatusBar severity after ShowStatusMessage");
  }

  DMFXAppPlugin::ClearStatusMessage(window);
  if (statusBar)
    expectTrue(statusBar->statusMessage().isEmpty(),
               "Scenario1: DMFXStatusBar message cleared");

  std::cout << "Scenario1: title="
            << DMFXAppPlugin::GetViewTitle(window).toStdString() << "\n";
  delete window;
}

void runScenario2FallbackStatusBar() {
  QMainWindow *window = buildWindowWithoutDMFXStatusBar();

  DMFXAppPlugin::ShowStatusMessage(window, "Fallback message",
                                   StatusMessageSeverity::Error);
  auto *dmfxBar = findStatusBar(window->statusBar());
  expectTrue(dmfxBar == nullptr,
             "Scenario2: window does not have a DMFXStatusBar");
  expectEqual(window->statusBar()->currentMessage(), "Fallback message",
              "Scenario2: plain QStatusBar message after ShowStatusMessage");

  DMFXAppPlugin::ClearStatusMessage(window);
  expectTrue(window->statusBar()->currentMessage().isEmpty(),
             "Scenario2: plain QStatusBar message cleared");

  std::cout << "Scenario2: status="
            << window->statusBar()->currentMessage().toStdString() << "\n";
  delete window;
}

void runScenario3MultiTableOperations() {
  QMainWindow *window = buildWindowWithTwoTables();

  expectEqual(DMFXAppPlugin::GetTableCellText(window, 0, 0, "FirstTable"),
              "first_a", "Scenario3: initial FirstTable[0][0]");
  expectEqual(DMFXAppPlugin::GetTableCellText(window, 0, 0, "SecondTable"),
              "second_a", "Scenario3: initial SecondTable[0][0]");
  expectEqual(DMFXAppPlugin::GetTableCellText(window, 0, 0), "first_a",
              "Scenario3: default table resolves to first table");

  const int newRow = DMFXAppPlugin::AddTableRow(
      window, {"second_c", "second_d"}, "SecondTable");
  expectEqual(newRow, 1, "Scenario3: AddTableRow returns appended row index");
  expectEqual(DMFXAppPlugin::GetTableCellText(window, 1, 0, "SecondTable"),
              "second_c", "Scenario3: SecondTable row added at column 0");
  expectEqual(DMFXAppPlugin::GetTableCellText(window, 1, 1, "SecondTable"),
              "second_d", "Scenario3: SecondTable row added at column 1");

  expectTrue(DMFXAppPlugin::SetTableCellText(window, 1, 1, "second_d_updated",
                                             "SecondTable"),
             "Scenario3: SetTableCellText succeeds");
  expectEqual(DMFXAppPlugin::GetTableCellText(window, 1, 1, "SecondTable"),
              "second_d_updated", "Scenario3: SetTableCellText updated value");

  expectTrue(DMFXAppPlugin::RemoveTableRow(window, 1, "SecondTable"),
             "Scenario3: RemoveTableRow succeeds");
  expectTrue(!DMFXAppPlugin::RemoveTableRow(window, 5, "SecondTable"),
             "Scenario3: RemoveTableRow fails for out-of-range row");

  expectTrue(
      DMFXAppPlugin::GetTableCellText(window, 0, 0, "NoSuchTable").isEmpty(),
      "Scenario3: unknown table name yields empty cell text");
  expectTrue(!DMFXAppPlugin::SetTableCellText(window, 0, 0, "x", "NoSuchTable"),
             "Scenario3: unknown table name fails SetTableCellText");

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
    expectTrue(false, "Scenario4: loadPlugins succeeds");
    return;
  }

  const std::vector<DMFXAppPlugin *> plugins = loader.plugins();
  expectEqual(static_cast<int>(plugins.size()), 1,
              "Scenario4: exactly one plugin loaded");
  if (plugins.empty())
    return;

  MapConfig config;
  QWidget *view = plugins.front()->CreateView(&config, nullptr);
  expectTrue(view != nullptr, "Scenario4: CreateView returns a widget");
  if (!view)
    return;

  expectEqual(DMFXAppPlugin::GetViewTitle(view), "My Api Test Plugin",
              "Scenario4: plugin view initial title");
  DMFXAppPlugin::SetViewTitle(view, "My Api Test Plugin Renamed");
  expectEqual(DMFXAppPlugin::GetViewTitle(view), "My Api Test Plugin Renamed",
              "Scenario4: plugin view title after SetViewTitle");

  DMFXAppPlugin::ShowStatusMessage(view, "Plugin ready",
                                   StatusMessageSeverity::Info);
  auto *window = qobject_cast<QMainWindow *>(view);
  auto *statusBar = window ? findStatusBar(window->statusBar()) : nullptr;
  expectTrue(statusBar != nullptr,
             "Scenario4: plugin window has a DMFXStatusBar");
  if (statusBar)
    expectEqual(statusBar->statusMessage(), "Plugin ready",
                "Scenario4: plugin status message after ShowStatusMessage");

  expectEqual(DMFXAppPlugin::GetTableCellText(view, 0, 0, "ApiTestTable"),
              "feature_a", "Scenario4: plugin table initial cell");
  const int newRow = DMFXAppPlugin::AddTableRow(view, {"feature_c", "enabled"});
  expectEqual(newRow, 2, "Scenario4: AddTableRow appends to plugin table");
  expectEqual(DMFXAppPlugin::GetTableCellText(view, 2, 0, "ApiTestTable"),
              "feature_c", "Scenario4: added row visible in plugin table");

  expectTrue(DMFXAppPlugin::RemoveTableRow(view, 0, "ApiTestTable"),
             "Scenario4: RemoveTableRow on plugin table succeeds");
  expectEqual(DMFXAppPlugin::GetTableCellText(view, 0, 0, "ApiTestTable"),
              "feature_b",
              "Scenario4: plugin table shifted after RemoveTableRow");

  std::cout << "Scenario4: title="
            << DMFXAppPlugin::GetViewTitle(view).toStdString() << " status="
            << (statusBar ? statusBar->statusMessage().toStdString()
                          : std::string("<none>"))
            << "\n";

  delete view;
}

} // namespace

int main(int argc, char **argv) {
  if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
  QApplication app(argc, argv);

  if (argc < 2) {
    std::cerr << "usage: dmfx-app-plugin-api-probe <plugin-path>\n";
    return 2;
  }

  runScenario1ViewTitleAndDMFXStatusBar();
  runScenario2FallbackStatusBar();
  runScenario3MultiTableOperations();
  runScenario4RealPlugin(QString::fromLocal8Bit(argv[1]));

  if (Failures != 0)
    return 1;

  std::cout << "DMFX app plugin API probe passed\n";
  return 0;
}
