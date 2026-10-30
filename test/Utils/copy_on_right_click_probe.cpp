#include <QApplication>
#include <QByteArray>
#include <QClipboard>
#include <QCoreApplication>
#include <QEventLoop>
#include <QMainWindow>
#include <QMouseEvent>
#include <QStatusBar>
#include <QTimer>
#include <QTreeWidget>

#include <dm/Charts/DMFXStatusBar.h>
#include <dm/Widgets/MapTableView.h>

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

void expectEqual(const QString &actual, const QString &expected,
                 const std::string &what) {
  if (actual == expected)
    return;
  std::cerr << "FAIL: " << what << " expected " << expected.toStdString()
            << " got " << actual.toStdString() << "\n";
  ++Failures;
}

void rightClickItem(QAbstractItemView &view, const QModelIndex &index) {
  const QRect itemRect = view.visualRect(index);
  const QPoint position = itemRect.center();
  QMouseEvent press(QEvent::MouseButtonPress, position,
                    view.viewport()->mapToGlobal(position), Qt::RightButton,
                    Qt::RightButton, Qt::NoModifier);
  QCoreApplication::sendEvent(view.viewport(), &press);
  QMouseEvent release(QEvent::MouseButtonRelease, position,
                      view.viewport()->mapToGlobal(position), Qt::RightButton,
                      Qt::NoButton, Qt::NoModifier);
  QCoreApplication::sendEvent(view.viewport(), &release);
  QApplication::processEvents();
}

void waitForStatusTimeout() {
  QEventLoop eventLoop;
  QTimer::singleShot(2100, &eventLoop, &QEventLoop::quit);
  eventLoop.exec();
}

} // namespace

int main(int argc, char **argv) {
  if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
  QApplication app(argc, argv);

  QMainWindow window;
  DMFX::DMFXStatusBar::enable(&window);

  auto *table = new DMFX::MapTableView(&window, 1, 1);
  table->setItem(0, 0, new QTableWidgetItem(QStringLiteral("table value")));
  window.setCentralWidget(table);
  window.resize(320, 160);
  window.show();
  QApplication::processEvents();

  rightClickItem(*table, table->model()->index(0, 0));
  expectEqual(QApplication::clipboard()->text(), QStringLiteral("table value"),
              "right-click copies table cell text");
  auto *statusBar = qobject_cast<DMFX::DMFXStatusBar *>(window.statusBar());
  expectTrue(statusBar != nullptr, "find DMFX status bar");
  if (!statusBar)
    return 1;
  expectEqual(statusBar->statusMessage(), QStringLiteral("Copied!"),
              "table copy shows right-side status message");
  expectEqual(window.statusBar()->currentMessage(), QStringLiteral("Idle"),
              "table copy preserves left-side status state");

  waitForStatusTimeout();
  expectEqual(statusBar->statusMessage(), QString(),
              "table copy status message expires after two seconds");

  auto *tree = new QTreeWidget(&window);
  tree->setColumnCount(1);
  tree->addTopLevelItem(
      new QTreeWidgetItem(QStringList{QStringLiteral("tree value")}));
  window.setCentralWidget(tree);
  tree->show();
  QApplication::processEvents();

  rightClickItem(*tree, tree->model()->index(0, 0));
  expectEqual(QApplication::clipboard()->text(), QStringLiteral("tree value"),
              "right-click copies tree item text");
  expectEqual(statusBar->statusMessage(), QStringLiteral("Copied!"),
              "tree copy shows right-side status message");

  if (Failures != 0)
    return 1;

  std::cout << "Right-click copy probe passed\n";
  return 0;
}
