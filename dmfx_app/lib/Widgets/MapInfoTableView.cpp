//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QFile>
#include <QHeaderView>
#include <dm/Config/DMFXContext.h>
#include <dm/Widgets/MapInfoTableView.h>

using namespace DMFX;

MapInfoTableView::MapInfoTableView(QWidget *parent,
                                   const DMFX::MapData *mapData)
    : MapTableView(parent, 0, 2),
      TableData(std::make_unique<MapInfoTableData>(mapData)),
      TableControl(std::make_unique<MapInfoTableControl>()) {
  DMFXContext ctx;
  prepareView(ctx);
}

bool MapInfoTableView::prepareView(DMFXContext &) {
  setSortingEnabled(false);
  setRowCount(0);
  if (!TableData->hasData())
    return false;

  const QStringList headers = {"Field", "Value"};
  const QStringList tips = {"Header field name", "Value from map file"};
  setHorizontalHeaderLabelsAndToolTip(headers, tips);

  for (const auto &row : TableData->getRows()) {
    const int r = rowCount();
    insertRow(r);
    setItem(r, 0, new QTableWidgetItem(QString::fromStdString(row.field)));
    setItem(r, 1, new QTableWidgetItem(QString::fromStdString(row.value)));
  }

  configure();
  return true;
}

void MapInfoTableView::configure() {
  setEditTriggers(QAbstractItemView::NoEditTriggers);
  setSelectionBehavior(QAbstractItemView::SelectRows);
  horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  horizontalHeader()->setStretchLastSection(false);
  verticalHeader()->hide();
  setSortingEnabled(false);
  QFile styleFile(":/StyleSheets/tableview_dark.qss");
  if (styleFile.open(QFile::ReadOnly))
    setStyleSheet(QString::fromLatin1(styleFile.readAll().trimmed()));
}

QTableWidget *MapInfoTableView::getView() const {
  return const_cast<MapInfoTableView *>(this);
}

bool MapInfoTableView::verifyView() const { return TableData->hasData(); }

bool MapInfoTableView::hasView() const { return true; }

bool MapInfoTableView::refreshView(std::string) { return false; }

MapInfoTableView::~MapInfoTableView() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying MapInfoTableView\n";
#endif
}

#include <dm/Widgets/moc_MapInfoTableView.cpp>
