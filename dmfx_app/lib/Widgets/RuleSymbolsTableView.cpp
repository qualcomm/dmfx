//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QFile>
#include <QHeaderView>
#include <QVBoxLayout>
#include <dm/Config/MapOptions.h>
#include <dm/Core/MapData.h>
#include <dm/Support/Util.h>
#include <dm/Widgets/MapTableView.h>
#include <dm/Widgets/MapTableWidgetItem.h>
#include <dm/Widgets/MapTableWidgetLocaleItem.h>
#include <dm/Widgets/RuleSymbolsTableView.h>

using namespace DMFX;

DMFX::RuleSymbolsTableView::RuleSymbolsTableView(QWidget *parent,
                                                 const MapConfig *,
                                                 DMFX::DMFXInfo *,
                                                 MapOptions *options,
                                                 const DMFX::MapData *mapData)
    : QWidget(parent), MapData(mapData), Options(options) {}

bool DMFX::RuleSymbolsTableView::prepareView(DMFXContext &) {
  setObjectName("RuleSymbolsTableView");

  QFile styleFile(":/StyleSheets/tableview_dark.qss");
  if (styleFile.open(QFile::ReadOnly))
    setStyleSheet(QString::fromLatin1(styleFile.readAll().trimmed()));

  if (!Table) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    Table = new MapTableView(this);
    Table->setObjectName("RuleSymbolsTable");
    Table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    Table->setSelectionBehavior(QAbstractItemView::SelectRows);
    Table->setSelectionMode(QAbstractItemView::SingleSelection);
    if (Table->horizontalHeader())
      Table->horizontalHeader()->setDefaultAlignment(Qt::AlignCenter |
                                                     Qt::AlignVCenter);
    layout->addWidget(Table);
    setLayout(layout);
  }

  IsPrepared = true;
  populateTable();
  return true;
}

void DMFX::RuleSymbolsTableView::showSymbolsForInputSection(
    MapDataTypes::InputSectionIDType inputSectionID) {
  SelectedInputSectionID = inputSectionID;
  HasSelection = true;
  if (!IsPrepared)
    return;
  populateTable();
}

void DMFX::RuleSymbolsTableView::populateTable() {
  if (!Table || !MapData)
    return;

  Table->setSortingEnabled(false);
  Table->clearContents();

  if (!HasSelection) {
    Table->setRowCount(0);
    Table->setColumnCount(5);
    Table->setHorizontalHeaderLabels(QStringList() << "Symbol"
                                                   << "Size (Bytes)"
                                                   << "Value"
                                                   << "Type"
                                                   << "Binding");
    return;
  }

  const auto &symbols = MapData->getResolvedSymbolVector();

  std::vector<std::pair<uint64_t, const DMFX::MapData::Symbol *>> matched;
  // Fetch only this section's symbols; retain original IDs for table actions.
  for (const auto index :
       MapData->getSymbolIDsForInputSection(SelectedInputSectionID)) {
    const auto &symbol = symbols[index];
    matched.push_back({index, &symbol});
  }

  std::vector<uint64_t> sizes;
  sizes.reserve(matched.size());
  for (const auto &entry : matched)
    sizes.push_back(entry.second->symbol_size);
  const auto sizeUnit = Util::getSizeUnit(sizes);
  Table->setColumnCount(5);
  Table->setHorizontalHeaderLabels(
      QStringList() << "Symbol" << Util::getSizeHeader("Size", sizeUnit)
                    << "Value"
                    << "Type"
                    << "Binding");

  Table->setRowCount(static_cast<int>(matched.size()));

  int row = 0;
  for (const auto &entry : matched) {
    const uint64_t symbolID = entry.first;
    const auto *symbol = entry.second;

    const QString symbolName =
        QString::fromStdString(MapData->getSymbolName(*symbol));
    auto *nameItem = new MapTableWidgetItem(symbolName, symbolID);
    nameItem->setToolTip(symbolName);
    Table->setItem(row, 0, nameItem);

    auto *sizeItem = new MapTableWidgetLocaleItem(Options, symbol->symbol_size,
                                                  row, 1, symbolID);
    sizeItem->setText(Util::formatSize(symbol->symbol_size, sizeUnit, Options));
    sizeItem->setToolTip(Util::formatExactBytes(symbol->symbol_size, Options));
    Table->setItem(row, 1, sizeItem);

    Table->setItem(
        row, 2,
        new MapTableWidgetItem(QString::fromStdString("0x") +
                                   QString::number(symbol->symbol_value, 16),
                               symbolID));

    const QString typeString =
        QString::fromStdString(MapData->getSymbolTypeString(*symbol));
    Table->setItem(row, 3, new MapTableWidgetItem(typeString, symbolID));

    const QString bindingString =
        QString::fromStdString(MapData->getSymbolBindingString(*symbol));
    Table->setItem(row, 4, new MapTableWidgetItem(bindingString, symbolID));

    ++row;
  }

  Table->setSortingEnabled(true);
}

#include <dm/Widgets/moc_RuleSymbolsTableView.cpp>
