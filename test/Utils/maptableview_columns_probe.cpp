//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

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

int Failures = 0;

void expectTrue(bool value, const std::string &what) {
  if (value)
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

int main(int argc, char **argv) {
  if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
  QApplication app(argc, argv);

  MapTableView view(nullptr, 2, 3);
  expectTrue(!view.isSortingEnabled(),
             "sorting is disabled while a table is populated");
  view.setHorizontalHeaderLabelsAndToolTip({"Col0", "Col1", "Col2"},
                                           {"Col0", "Col1", "Col2"});
  expectTrue(dynamic_cast<ClosableHeaderView *>(view.horizontalHeader()) !=
                 nullptr,
             "closable header is installed");
  expectTrue(view.wordWrap(), "table cells wrap long text");
  expectTrue(
      view.horizontalHeader()->sectionResizeMode(0) == QHeaderView::Stretch &&
          view.horizontalHeader()->sectionResizeMode(1) ==
              QHeaderView::Stretch &&
          view.horizontalHeader()->sectionResizeMode(2) == QHeaderView::Stretch,
      "table columns share available width");
  expectTrue(view.verticalHeader()->sectionResizeMode(0) ==
                 QHeaderView::ResizeToContents,
             "table rows resize for wrapped text");
  expectTrue(!view.hasUniformRowHeights(),
             "table rows do not use uniform heights by default");

  view.setUniformRowHeights(true);
  expectTrue(view.hasUniformRowHeights(), "uniform row heights are enabled");
  expectTrue(view.verticalHeader()->sectionResizeMode(0) == QHeaderView::Fixed,
             "uniform row heights use a fixed vertical header");
  view.setUniformRowHeights(false);
  expectTrue(!view.hasUniformRowHeights(), "uniform row heights are disabled");
  expectTrue(view.verticalHeader()->sectionResizeMode(0) ==
                 QHeaderView::ResizeToContents,
             "wrapped table rows restore content sizing");

  view.resize(360, 120);
  view.show();
  QApplication::processEvents();
  clickHeaderCloseButton(view, 1);
  expectTrue(view.isColumnHidden(1),
             "header close button hides the column in the view");
  expectTrue(view.getHiddenColumns().size() == 1,
             "hiding column tracks one hidden column");
  expectTrue(view.getHiddenColumns().contains(1),
             "hidden column is tracked by logical index");
  expectEqual(view.getHiddenColumns().value(1), "Col1",
              "hidden column retains its label");

  view.restoreColumn(1);
  expectTrue(!view.isColumnHidden(1), "restoring column shows it in the view");
  expectTrue(view.getHiddenColumns().isEmpty(),
             "restoring column clears hidden-column tracking");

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
  expectTrue(columnsButton != nullptr, "toolbar has Columns button");
  expectTrue(columnsMenu != nullptr, "toolbar has hidden-columns menu");
  expectTrue(columnsAction != nullptr, "toolbar has Columns widget action");
  expectTrue(columnsAction && !columnsAction->isVisible(),
             "Columns button starts hidden");

  firstView.hideColumnByLogicalIndex(1);
  expectTrue(columnsAction && columnsAction->isVisible(),
             "hiding a column shows the Columns button");
  expectTrue(columnsMenu && columnsMenu->actions().size() == 1,
             "hidden column adds one restore action");
  if (columnsMenu && !columnsMenu->actions().isEmpty()) {
    expectEqual(columnsMenu->actions().constFirst()->text(), "First Value",
                "restore action uses the hidden column label");
    columnsMenu->actions().constFirst()->trigger();
  }
  expectTrue(!firstView.isColumnHidden(1),
             "restore action shows the correct table column");
  expectTrue(columnsAction && !columnsAction->isVisible(),
             "restoring the last column hides the Columns button");

  secondView.hideColumnByLogicalIndex(0);
  expectTrue(columnsMenu && columnsMenu->actions().size() == 1,
             "second table column adds a restore action");
  if (columnsMenu && !columnsMenu->actions().isEmpty())
    columnsMenu->actions().constFirst()->trigger();
  expectTrue(!secondView.isColumnHidden(0),
             "restore action supports another table in the view");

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
  expectEqual(sortableView.item(0, 0)->text(), "a",
              "first header click sorts ascending");
  clickHeaderSection(sortableView, 0);
  expectEqual(sortableView.item(0, 0)->text(), "z",
              "second header click sorts descending");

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
  expectEqual(pairedView.item(0, 0)->text(), "a",
              "sorting orders populated rows");
  expectEqual(pairedView.item(0, 1)->text(), "a-value",
              "sorting preserves populated row values");

  MapTableView sizeSortedView(nullptr, 3, 2);
  sizeSortedView.setHorizontalHeaderLabels({"Name", "Size (Bytes)"});
  sizeSortedView.setItem(0, 0, new QTableWidgetItem("small"));
  sizeSortedView.setItem(0, 1, new NumericTableWidgetItem(9));
  sizeSortedView.setItem(1, 0, new QTableWidgetItem("large"));
  sizeSortedView.setItem(1, 1, new NumericTableWidgetItem(100));
  sizeSortedView.setItem(2, 0, new QTableWidgetItem("medium"));
  sizeSortedView.setItem(2, 1, new NumericTableWidgetItem(20));
  sizeSortedView.setSortingEnabled(true);
  expectEqual(sizeSortedView.item(0, 0)->text(), "large",
              "size column sorts descending by default");
  expectTrue(sizeSortedView.horizontalHeader()->sortIndicatorSection() == 1 &&
                 sizeSortedView.horizontalHeader()->sortIndicatorOrder() ==
                     Qt::DescendingOrder,
             "size sort indicator is descending");

  if (Failures != 0)
    return 1;
  std::cout << "MapTableView closable columns probe passed\n";
  std::cout << "MapTableView header sorting probe passed\n";
  std::cout << "Toolbar column restore menu probe passed\n";
  return 0;
}
