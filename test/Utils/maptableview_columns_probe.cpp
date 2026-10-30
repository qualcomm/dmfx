//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include "gtest_support.h"

#include <QApplication>
#include <QByteArray>
#include <QCoreApplication>
#include <QHeaderView>
#include <QMenu>
#include <QMouseEvent>
#include <QToolBar>
#include <QToolButton>
#include <QWidget>
#include <dm/Widgets/ClosableHeaderView.h>
#include <dm/Widgets/MapTableView.h>
#include <dm/Widgets/TableColumnVisibility.h>

#include <iostream>
#include <string>

using namespace DMFX;

namespace {

class NumericTableWidgetItem : public QTableWidgetItem {
public:
  explicit NumericTableWidgetItem(uint64_t value)
      : QTableWidgetItem(QString::number(value)), Value(value) {}

  bool operator<(const QTableWidgetItem &other) const override {
    const auto *otherItem =
        dynamic_cast<const NumericTableWidgetItem *>(&other);
    return otherItem ? Value < otherItem->Value
                     : QTableWidgetItem::operator<(other);
  }

private:
  uint64_t Value = 0;
};

void clickHeaderSection(QTableWidget &table, int logicalIndex) {
  QHeaderView *header = table.horizontalHeader();
  const QPoint position(header->sectionViewportPosition(logicalIndex) + 5,
                        header->viewport()->height() / 2);
  QMouseEvent press(QEvent::MouseButtonPress, position,
                    header->viewport()->mapToGlobal(position), Qt::LeftButton,
                    Qt::LeftButton, Qt::NoModifier);
  QCoreApplication::sendEvent(header->viewport(), &press);
  QMouseEvent release(QEvent::MouseButtonRelease, position,
                      header->viewport()->mapToGlobal(position), Qt::LeftButton,
                      Qt::NoButton, Qt::NoModifier);
  QCoreApplication::sendEvent(header->viewport(), &release);
  QApplication::processEvents();
}

void clickHeaderCloseButton(QTableWidget &table, int logicalIndex) {
  QHeaderView *header = table.horizontalHeader();
  const QPoint position(header->sectionViewportPosition(logicalIndex) +
                            header->sectionSize(logicalIndex) - 10,
                        header->viewport()->height() / 2);
  QMouseEvent move(QEvent::MouseMove, position,
                   header->viewport()->mapToGlobal(position), Qt::NoButton,
                   Qt::NoButton, Qt::NoModifier);
  QCoreApplication::sendEvent(header->viewport(), &move);
  QMouseEvent press(QEvent::MouseButtonPress, position,
                    header->viewport()->mapToGlobal(position), Qt::LeftButton,
                    Qt::LeftButton, Qt::NoModifier);
  QCoreApplication::sendEvent(header->viewport(), &press);
  QMouseEvent release(QEvent::MouseButtonRelease, position,
                      header->viewport()->mapToGlobal(position), Qt::LeftButton,
                      Qt::NoButton, Qt::NoModifier);
  QCoreApplication::sendEvent(header->viewport(), &release);
  QApplication::processEvents();
}

} // namespace

TEST(MapTableViewColumns, ClosableColumnsAndRowSizing) {
  MapTableView view(nullptr, 2, 3);
  EXPECT_FALSE(view.isSortingEnabled())
      << "sorting is disabled while a table is populated";
  view.setHorizontalHeaderLabelsAndToolTip({"Col0", "Col1", "Col2"},
                                           {"Col0", "Col1", "Col2"});
  EXPECT_NE(nullptr,
            dynamic_cast<ClosableHeaderView *>(view.horizontalHeader()))
      << "closable header is installed";
  EXPECT_TRUE(view.wordWrap()) << "table cells wrap long text";
  EXPECT_TRUE(
      view.horizontalHeader()->sectionResizeMode(0) == QHeaderView::Stretch &&
      view.horizontalHeader()->sectionResizeMode(1) == QHeaderView::Stretch &&
      view.horizontalHeader()->sectionResizeMode(2) == QHeaderView::Stretch)
      << "table columns share available width";
  EXPECT_EQ(QHeaderView::ResizeToContents,
            view.verticalHeader()->sectionResizeMode(0))
      << "table rows resize for wrapped text";
  EXPECT_FALSE(view.hasUniformRowHeights())
      << "table rows do not use uniform heights by default";

  view.setUniformRowHeights(true);
  EXPECT_TRUE(view.hasUniformRowHeights()) << "uniform row heights are enabled";
  EXPECT_EQ(QHeaderView::Fixed, view.verticalHeader()->sectionResizeMode(0))
      << "uniform row heights use a fixed vertical header";
  view.setUniformRowHeights(false);
  EXPECT_FALSE(view.hasUniformRowHeights())
      << "uniform row heights are disabled";
  EXPECT_EQ(QHeaderView::ResizeToContents,
            view.verticalHeader()->sectionResizeMode(0))
      << "wrapped table rows restore content sizing";

  view.resize(360, 120);
  view.show();
  QApplication::processEvents();
  clickHeaderCloseButton(view, 1);
  EXPECT_TRUE(view.isColumnHidden(1))
      << "header close button hides the column in the view";
  EXPECT_EQ(1, view.getHiddenColumns().size())
      << "hiding column tracks one hidden column";
  EXPECT_TRUE(view.getHiddenColumns().contains(1))
      << "hidden column is tracked by logical index";
  EXPECT_EQ("Col1", view.getHiddenColumns().value(1))
      << "hidden column retains its label";

  view.restoreColumn(1);
  EXPECT_FALSE(view.isColumnHidden(1))
      << "restoring column shows it in the view";
  EXPECT_TRUE(view.getHiddenColumns().isEmpty())
      << "restoring column clears hidden-column tracking";

  ASSERT_FALSE(HasFailure());
  std::cout << "MapTableView closable columns probe passed\n";
}

TEST(MapTableViewColumns, HeaderSorting) {
  MapTableView sortableView(nullptr, 3, 1);
  sortableView.setHorizontalHeaderLabels({"Value"});
  sortableView.setSortingEnabled(false);
  sortableView.setItem(0, 0, new QTableWidgetItem("z"));
  sortableView.setItem(1, 0, new QTableWidgetItem("a"));
  sortableView.setItem(2, 0, new QTableWidgetItem("m"));
  sortableView.setSortingEnabled(true);
  sortableView.resize(240, 120);
  sortableView.show();
  QApplication::processEvents();

  clickHeaderSection(sortableView, 0);
  EXPECT_EQ("a", sortableView.item(0, 0)->text())
      << "first header click sorts ascending";
  clickHeaderSection(sortableView, 0);
  EXPECT_EQ("z", sortableView.item(0, 0)->text())
      << "second header click sorts descending";

  MapTableView pairedView(nullptr, 3, 2);
  pairedView.setHorizontalHeaderLabels({"Name", "Value"});
  pairedView.setItem(0, 0, new QTableWidgetItem("z"));
  pairedView.setItem(0, 1, new QTableWidgetItem("z-value"));
  pairedView.setItem(1, 0, new QTableWidgetItem("a"));
  pairedView.setItem(1, 1, new QTableWidgetItem("a-value"));
  pairedView.setItem(2, 0, new QTableWidgetItem("m"));
  pairedView.setItem(2, 1, new QTableWidgetItem("m-value"));
  pairedView.setSortingEnabled(true);
  pairedView.sortItems(0, Qt::AscendingOrder);
  EXPECT_EQ("a", pairedView.item(0, 0)->text())
      << "sorting orders populated rows";
  EXPECT_EQ("a-value", pairedView.item(0, 1)->text())
      << "sorting preserves populated row values";

  MapTableView sizeSortedView(nullptr, 3, 2);
  sizeSortedView.setHorizontalHeaderLabels({"Name", "Size (Bytes)"});
  sizeSortedView.setItem(0, 0, new QTableWidgetItem("small"));
  sizeSortedView.setItem(0, 1, new NumericTableWidgetItem(9));
  sizeSortedView.setItem(1, 0, new QTableWidgetItem("large"));
  sizeSortedView.setItem(1, 1, new NumericTableWidgetItem(100));
  sizeSortedView.setItem(2, 0, new QTableWidgetItem("medium"));
  sizeSortedView.setItem(2, 1, new NumericTableWidgetItem(20));
  sizeSortedView.setSortingEnabled(true);
  EXPECT_EQ("large", sizeSortedView.item(0, 0)->text())
      << "size column sorts descending by default";
  EXPECT_TRUE(sizeSortedView.horizontalHeader()->sortIndicatorSection() == 1 &&
              sizeSortedView.horizontalHeader()->sortIndicatorOrder() ==
                  Qt::DescendingOrder)
      << "size sort indicator is descending";

  ASSERT_FALSE(HasFailure());
  std::cout << "MapTableView header sorting probe passed\n";
}

TEST(MapTableViewColumns, ToolbarColumnRestoreMenu) {
  QWidget tableContainer;
  MapTableView firstView(&tableContainer, 1, 2);
  firstView.setObjectName(QStringLiteral("FirstTableView"));
  firstView.setHorizontalHeaderLabels({"First Name", "First Value"});
  MapTableView secondView(&tableContainer, 1, 2);
  secondView.setObjectName(QStringLiteral("SecondTableView"));
  secondView.setHorizontalHeaderLabels({"Second Name", "Second Value"});
  QToolBar toolbar;
  addTableColumnVisibilityMenu(&toolbar, &tableContainer);
  auto *columnsButton =
      toolbar.findChild<QToolButton *>(QStringLiteral("ColumnsToolButton"));
  auto *columnsMenu =
      toolbar.findChild<QMenu *>(QStringLiteral("HiddenColumnsMenu"));
  QAction *columnsAction = nullptr;
  for (QAction *action : toolbar.actions()) {
    if (toolbar.widgetForAction(action) == columnsButton) {
      columnsAction = action;
      break;
    }
  }
  EXPECT_NE(nullptr, columnsButton) << "toolbar has Columns button";
  EXPECT_NE(nullptr, columnsMenu) << "toolbar has hidden-columns menu";
  EXPECT_NE(nullptr, columnsAction) << "toolbar has Columns widget action";
  EXPECT_TRUE(columnsAction && !columnsAction->isVisible())
      << "Columns button starts hidden";

  firstView.hideColumnByLogicalIndex(1);
  EXPECT_TRUE(columnsAction && columnsAction->isVisible())
      << "hiding a column shows the Columns button";
  EXPECT_TRUE(columnsMenu && columnsMenu->actions().size() == 1)
      << "hidden column adds one restore action";
  if (columnsMenu && !columnsMenu->actions().isEmpty()) {
    EXPECT_EQ("First Value", columnsMenu->actions().constFirst()->text())
        << "restore action uses the hidden column label";
    columnsMenu->actions().constFirst()->trigger();
  }
  EXPECT_FALSE(firstView.isColumnHidden(1))
      << "restore action shows the correct table column";
  EXPECT_TRUE(columnsAction && !columnsAction->isVisible())
      << "restoring the last column hides the Columns button";

  secondView.hideColumnByLogicalIndex(0);
  EXPECT_TRUE(columnsMenu && columnsMenu->actions().size() == 1)
      << "second table column adds a restore action";
  if (columnsMenu && !columnsMenu->actions().isEmpty())
    columnsMenu->actions().constFirst()->trigger();
  EXPECT_FALSE(secondView.isColumnHidden(0))
      << "restore action supports another table in the view";

  ASSERT_FALSE(HasFailure());
  std::cout << "Toolbar column restore menu probe passed\n";
}
