// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QApplication>
#include <QByteArray>
#include <QClipboard>
#include <QCoreApplication>
#include <QDeadlineTimer>
#include <QMainWindow>
#include <QMouseEvent>
#include <QStatusBar>
#include <QThread>
#include <QTreeWidget>

#include <dm/Charts/DMFXStatusBar.h>
#include <dm/Widgets/MapTableView.h>

#include <iostream>
#include <string>

namespace {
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

void waitForStatusTimeout(const DMFX::DMFXStatusBar &statusBar) {
  // The message should clear after about 2000 ms. The 5000 ms limit leaves
  // room for timer drift and slow CI machines. Passing runs do not wait the
  // full time because the loop exits once the message is cleared.
  QDeadlineTimer deadline(5000);
  while (!statusBar.statusMessage().isEmpty() && !deadline.hasExpired()) {
    QCoreApplication::processEvents();
    QThread::msleep(10);
  }
}

} // namespace

TEST(RightClickCopy, CopiesTableAndTreeValuesWithStatus) {
  QMainWindow window;
  DMFX::DMFXStatusBar::enable(&window);

  auto *table = new DMFX::MapTableView(&window, 1, 1);
  table->setItem(0, 0, new QTableWidgetItem(QStringLiteral("table value")));
  window.setCentralWidget(table);
  window.resize(320, 160);
  window.show();
  QApplication::processEvents();

  rightClickItem(*table, table->model()->index(0, 0));
  EXPECT_EQ(QStringLiteral("table value"), QApplication::clipboard()->text())
      << "right-click copies table cell text";
  auto *statusBar = qobject_cast<DMFX::DMFXStatusBar *>(window.statusBar());
  EXPECT_NE(nullptr, statusBar) << "find DMFX status bar";
  if (!statusBar)
    FAIL() << "Cannot continue this scenario";
  EXPECT_EQ(QStringLiteral("Copied!"), statusBar->statusMessage())
      << "table copy shows right-side status message";
  EXPECT_EQ(QStringLiteral("Idle"), window.statusBar()->currentMessage())
      << "table copy preserves left-side status state";

  waitForStatusTimeout(*statusBar);
  EXPECT_EQ(QString(), statusBar->statusMessage())
      << "table copy status message expires after two seconds";

  auto *tree = new QTreeWidget(&window);
  tree->setColumnCount(1);
  tree->addTopLevelItem(
      new QTreeWidgetItem(QStringList{QStringLiteral("tree value")}));
  window.setCentralWidget(tree);
  tree->show();
  QApplication::processEvents();

  rightClickItem(*tree, tree->model()->index(0, 0));
  EXPECT_EQ(QStringLiteral("tree value"), QApplication::clipboard()->text())
      << "right-click copies tree item text";
  EXPECT_EQ(QStringLiteral("Copied!"), statusBar->statusMessage())
      << "tree copy shows right-side status message";

  if (testing::Test::HasFailure())
    return;

  std::cout << "Right-click copy probe passed\n";
}
