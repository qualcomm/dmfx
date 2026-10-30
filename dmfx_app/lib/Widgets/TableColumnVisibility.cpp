//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QAction>
#include <QMenu>
#include <QPointer>
#include <QSet>
#include <QToolBar>
#include <QToolButton>
#include <dm/Widgets/MapTableView.h>
#include <dm/Widgets/TableColumnVisibility.h>

using namespace DMFX;

namespace {

QString tableLabel(MapTableView *table) {
  if (!table)
    return QString();

  QString label = table->objectName();
  if (label.endsWith(QStringLiteral("TableView")))
    label.chop(9);
  else if (label.endsWith(QStringLiteral("Table")))
    label.chop(5);
  return label;
}

class TableColumnVisibilityController final : public QObject {
public:
  TableColumnVisibilityController(QToolBar *toolbar, QWidget *tableContainer)
      : QObject(toolbar), Toolbar(toolbar) {
    if (!Toolbar || !tableContainer)
      return;

    Menu = new QMenu(Toolbar);
    Menu->setObjectName("HiddenColumnsMenu");
    Button = new QToolButton(Toolbar);
    Button->setObjectName("ColumnsToolButton");
    Button->setText(tr("Columns"));
    Button->setPopupMode(QToolButton::InstantPopup);
    Button->setMenu(Menu);
    ButtonAction = Toolbar->addWidget(Button);
    ButtonAction->setVisible(false);

    if (auto *table = qobject_cast<MapTableView *>(tableContainer))
      addTable(table);
    for (MapTableView *table : tableContainer->findChildren<MapTableView *>())
      addTable(table);
    rebuildMenu();
  }

private:
  void addTable(MapTableView *table) {
    if (!table)
      return;
    for (const QPointer<MapTableView> &existing : Tables) {
      if (existing == table)
        return;
    }

    Tables.append(QPointer<MapTableView>(table));
    connect(table, &MapTableView::hiddenColumnsChanged, this,
            &TableColumnVisibilityController::rebuildMenu,
            Qt::UniqueConnection);
    connect(table, &QObject::destroyed, this, [this, table]() {
      for (auto &entry : Tables)
        if (entry.data() == table)
          entry.clear();
      rebuildMenu();
    });
  }

  void rebuildMenu() {
    if (!Menu || !ButtonAction)
      return;

    Menu->clear();
    struct HiddenColumn {
      QPointer<MapTableView> table;
      int logicalIndex = -1;
      QString label;
    };
    QList<HiddenColumn> hiddenColumns;
    QHash<QString, int> labelCounts;

    for (const QPointer<MapTableView> &table : Tables) {
      if (!table)
        continue;
      const QMap<int, QString> &hidden = table->getHiddenColumns();
      for (auto iterator = hidden.constBegin(); iterator != hidden.constEnd();
           ++iterator) {
        hiddenColumns.append({table, iterator.key(), iterator.value()});
        ++labelCounts[iterator.value()];
      }
    }

    ButtonAction->setVisible(!hiddenColumns.isEmpty());
    for (const HiddenColumn &hiddenColumn : hiddenColumns) {
      if (!hiddenColumn.table)
        continue;
      QString actionText = hiddenColumn.label;
      if (labelCounts.value(hiddenColumn.label) > 1) {
        const QString label = tableLabel(hiddenColumn.table);
        if (!label.isEmpty())
          actionText = label + QStringLiteral(": ") + actionText;
      }
      QAction *action = Menu->addAction(actionText);
      const QPointer<MapTableView> table = hiddenColumn.table;
      const int logicalIndex = hiddenColumn.logicalIndex;
      connect(action, &QAction::triggered, this, [table, logicalIndex]() {
        if (table)
          table->restoreColumn(logicalIndex);
      });
    }
  }

  QPointer<QToolBar> Toolbar;
  QMenu *Menu = nullptr;
  QToolButton *Button = nullptr;
  QAction *ButtonAction = nullptr;
  QList<QPointer<MapTableView>> Tables;
};

} // namespace

void DMFX::addTableColumnVisibilityMenu(QToolBar *toolbar,
                                        QWidget *tableContainer) {
  if (!toolbar || !tableContainer ||
      toolbar->findChild<QToolButton *>(QStringLiteral("ColumnsToolButton")))
    return;
  new TableColumnVisibilityController(toolbar, tableContainer);
}
