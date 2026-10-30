//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Charts/MapToolBar.h>
#include <dm/Widgets/MapTableView.h>

using namespace DMFX;

void MapToolBar::connectTableView(MapTableView *tableView) {
  if (!tableView)
    return;
  for (const QPointer<MapTableView> &existing : TableViews) {
    if (existing == tableView)
      return;
  }
  TableViews.append(QPointer<MapTableView>(tableView));
  connect(tableView, &MapTableView::hiddenColumnsChanged, this,
          &MapToolBar::onHiddenColumnsChanged, Qt::UniqueConnection);
  connect(tableView, &QObject::destroyed, this,
          &MapToolBar::onHiddenColumnsChanged);
  rebuildHiddenColumnsMenu();
}

void MapToolBar::onHiddenColumnsChanged() { rebuildHiddenColumnsMenu(); }

void MapToolBar::rebuildHiddenColumnsMenu() {
  if (!HiddenColumnsBtnAction || !HiddenColumnsMenu)
    return;

  HiddenColumnsMenu->clear();
  bool hasHiddenColumns = false;
  for (const QPointer<MapTableView> &tableView : TableViews) {
    if (!tableView)
      continue;
    const QMap<int, QString> &hiddenColumns = tableView->getHiddenColumns();
    for (auto iterator = hiddenColumns.constBegin();
         iterator != hiddenColumns.constEnd(); ++iterator) {
      hasHiddenColumns = true;
      const int logicalIndex = iterator.key();
      QAction *action = HiddenColumnsMenu->addAction(iterator.value());
      connect(action, &QAction::triggered, this, [tableView, logicalIndex]() {
        if (tableView)
          tableView->restoreColumn(logicalIndex);
      });
    }
  }
  HiddenColumnsBtnAction->setVisible(hasHiddenColumns);
}

#include <dm/Charts/moc_MapToolBar.cpp>
