//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QtWidgets>
#include <dm/Support/MsgHandler.h>
#include <dm/Widgets/ClosableHeaderView.h>
#include <dm/Widgets/MapTableView.h>
#include <dm/Widgets/MapTableWidgetItem.h>

using namespace DMFX;

namespace {

int findSizeColumn(const QTableWidget *table) {
  if (!table)
    return -1;

  int fallbackColumn = -1;
  for (int column = 0; column < table->columnCount(); ++column) {
    const QTableWidgetItem *headerItem = table->horizontalHeaderItem(column);
    const QString header =
        headerItem ? headerItem->text().trimmed() : QString();
    const QString label = header.section(QStringLiteral(" ("), 0, 0);
    if (label == QStringLiteral("New Size"))
      return column;
    if (label == QStringLiteral("Size"))
      fallbackColumn = column;
    else if (fallbackColumn < 0 && label.endsWith(QStringLiteral(" Size")))
      fallbackColumn = column;
  }
  return fallbackColumn;
}

void enableDefaultCellTooltips(QTableWidget *table) {
  if (!table)
    return;

  QObject::connect(table, &QTableWidget::itemChanged, table,
                   [](QTableWidgetItem *item) {
                     if (!item)
                       return;
                     if (!item->toolTip().isEmpty())
                       return;
                     const QString text = item->text();
                     if (!text.isEmpty())
                       item->setToolTip(text);
                   });
}
} // namespace

MapTableView::MapTableView(QWidget *parent, int rows, int columns)
    : QTableWidget(rows, columns, parent) {
  auto *header = new ClosableHeaderView(Qt::Horizontal, this);
  setHorizontalHeader(header);
  if (horizontalHeader()) {
    horizontalHeader()->setDefaultAlignment(Qt::AlignCenter | Qt::AlignVCenter);
    horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    horizontalHeader()->setStretchLastSection(false);
  }
  setWordWrap(true);
  verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
  connect(header, &ClosableHeaderView::sectionCloseClicked, this,
          &MapTableView::hideColumnByLogicalIndex, Qt::UniqueConnection);
  connect(header, &QHeaderView::sectionClicked, this,
          &MapTableView::sortByColumn, Qt::QueuedConnection);
  setSortingEnabled(false);
  enableDefaultCellTooltips(this);
}

bool MapTableView::prepareView(DMFXContext &) { return true; }

QTableWidget *MapTableView::getView() const {
  return const_cast<MapTableView *>(this);
}

bool MapTableView::verifyView() const { return true; }

MapTableView::~MapTableView() {}

bool MapTableView::hasView() const { return true; }

void MapTableView::configure() {}

void MapTableView::setSortingEnabled(bool enable) {
  QTableWidget::setSortingEnabled(enable);
  if (horizontalHeader()) {
    horizontalHeader()->setSectionsClickable(enable);
    horizontalHeader()->setSortIndicatorShown(enable);
  }
  if (!enable) {
    LastSortedColumn = -1;
    return;
  }

  sortBySizeColumn();
}

void MapTableView::setUniformRowHeights(bool enable) {
  UniformRowHeights = enable;
  verticalHeader()->setSectionResizeMode(
      enable ? QHeaderView::Fixed : QHeaderView::ResizeToContents);
}

void MapTableView::sortBySizeColumn() {
  const int sizeColumn = findSizeColumn(this);
  if (sizeColumn < 0)
    return;

  LastSortedColumn = sizeColumn;
  LastSortOrder = Qt::DescendingOrder;
  horizontalHeader()->setSortIndicator(sizeColumn, Qt::DescendingOrder);
  sortItems(sizeColumn, Qt::DescendingOrder);
}

void MapTableView::sortByColumn(int logicalIndex) {
  if (!isSortingEnabled() || logicalIndex < 0 || logicalIndex >= columnCount())
    return;

  Qt::SortOrder order = Qt::AscendingOrder;
  if (LastSortedColumn == logicalIndex && LastSortOrder == Qt::AscendingOrder) {
    order = Qt::DescendingOrder;
  }

  LastSortedColumn = logicalIndex;
  LastSortOrder = order;
  horizontalHeader()->setSortIndicator(logicalIndex, order);
  sortItems(logicalIndex, order);
}

void MapTableView::clearExcludeList() { ExcludeTableDataIDs.clear(); }

bool MapTableView::getIsBeingEdited() const { return IsBeingEdited; }

void MapTableView::setIsBeingEdited(bool state) { IsBeingEdited = state; }

void MapTableView::hideColumnByLogicalIndex(int logicalIndex) {
  if (logicalIndex < 0 || logicalIndex >= columnCount())
    return;

  QString label;
  QTableWidgetItem *headerItem = horizontalHeaderItem(logicalIndex);
  if (headerItem)
    label = headerItem->text().trimmed();
  if (label.isEmpty())
    label = QString("Column %1").arg(logicalIndex);

  HiddenColumns.insert(logicalIndex, label);
  hideColumn(logicalIndex);
  emit hiddenColumnsChanged();
}

void MapTableView::restoreColumn(int logicalIndex) {
  HiddenColumns.remove(logicalIndex);
  showColumn(logicalIndex);
  emit hiddenColumnsChanged();
}

bool MapTableView::addCheckBoxToTableRows() {
  setIsBeingEdited(true);
  const int rows = rowCount();
  for (int row = 0; row < rows; row++) {
    if (columnSpan(row, 0) > 1)
      continue;
    MapTableWidgetItem *rowItem =
        dynamic_cast<MapTableWidgetItem *>(item(row, 0));
    if (!rowItem)
      return false;
    rowItem->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsSelectable |
                      Qt::ItemIsEnabled);
    rowItem->setCheckState(Qt::Checked);
    if (rowItem->checkState() != Qt::Checked)
      return false;
  }
  return true;
}

void MapTableView::setHorizontalHeaderLabelsAndToolTip(
    const QStringList &header, const QStringList &headerToolTip) {
  for (int i = 0; i < columnCount(); i++) {
    QTableWidgetItem *headerItem = horizontalHeaderItem(i);
    if (!headerItem)
      headerItem = new QTableWidgetItem(header[i]);
    headerItem->setTextAlignment(Qt::AlignCenter | Qt::AlignVCenter);
    headerItem->setToolTip(headerToolTip[i]);
    setHorizontalHeaderItem(i, headerItem);
  }
}

void MapTableView::hideAllRows() {
  for (int rowNum = 0; rowNum < rowCount(); rowNum++)
    if (!isRowHidden(rowNum))
      setRowHidden(rowNum, true);
}

bool MapTableView::restoreTableRows() {
  setIsBeingEdited(false);
  const int rows = rowCount();
  for (int row = 0; row < rows; row++) {
    if (columnSpan(row, 0) > 1)
      continue;
    MapTableWidgetItem *rowItem =
        dynamic_cast<MapTableWidgetItem *>(item(row, 0));
    if (!rowItem)
      return false;
    if (rowItem->checkState() == Qt::Unchecked &&
        rowItem->flags() & Qt::ItemIsUserCheckable) {
      ExcludeTableDataIDs.insert(rowItem->getTableDataID());
    }
    // To remove checkbox from table view
    rowItem->setData(Qt::CheckStateRole, QVariant());
  }
  return true;
}

bool MapTableView::refreshView(std::string) { return true; }

#include <dm/Widgets/moc_MapTableView.cpp>
