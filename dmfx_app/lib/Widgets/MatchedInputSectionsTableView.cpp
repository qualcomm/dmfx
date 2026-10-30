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
#include <dm/Widgets/MatchedInputSectionsTableView.h>

#include <utility>
#include <vector>

using namespace DMFX;

DMFX::MatchedInputSectionsTableView::MatchedInputSectionsTableView(
    QWidget *parent, const MapConfig *, DMFX::DMFXInfo *, MapOptions *options,
    const DMFX::MapData *mapData)
    : QWidget(parent), MapData(mapData), Options(options) {}

bool DMFX::MatchedInputSectionsTableView::prepareView(DMFXContext &) {
  setObjectName("MatchedInputSectionsTableView");

  QFile styleFile(":/StyleSheets/tableview_dark.qss");
  if (styleFile.open(QFile::ReadOnly))
    setStyleSheet(QString::fromLatin1(styleFile.readAll().trimmed()));

  if (!Table) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    Table = new MapTableView(this);
    Table->setObjectName("MatchedInputSectionsTable");
    Table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    Table->setSelectionBehavior(QAbstractItemView::SelectRows);
    Table->setSelectionMode(QAbstractItemView::SingleSelection);
    if (Table->horizontalHeader())
      Table->horizontalHeader()->setDefaultAlignment(Qt::AlignCenter |
                                                     Qt::AlignVCenter);
    layout->addWidget(Table);
    setLayout(layout);

    connect(Table, &QTableWidget::cellClicked, this,
            &DMFX::MatchedInputSectionsTableView::handleInputSectionCellClick,
            Qt::UniqueConnection);
  }

  IsPrepared = true;
  populateTable();
  return true;
}

void DMFX::MatchedInputSectionsTableView::showInputSectionsForRule(
    MapDataTypes::RuleIDType ruleID) {
  SelectedRuleID = ruleID;
  HasSelection = true;
  if (!IsPrepared)
    return;
  populateTable();
}

void DMFX::MatchedInputSectionsTableView::populateTable() {
  if (!Table || !MapData)
    return;

  Table->setSortingEnabled(false);
  Table->clearContents();

  if (!HasSelection) {
    Table->setRowCount(0);
    Table->setColumnCount(3);
    Table->setHorizontalHeaderLabels(QStringList() << "Input Section"
                                                   << "Input File"
                                                   << "Size (Bytes)");
    return;
  }

  const auto &inputSections = MapData->getInputSectionVector();

  std::vector<std::pair<size_t, const DMFX::MapData::InputSection *>> matched;
  // Indexed IDs preserve source order and identity without a full-map scan.
  for (const auto index : MapData->getInputSectionIDsForRule(SelectedRuleID)) {
    const auto &section = inputSections[index];
    matched.emplace_back(index, &section);
  }

  std::vector<uint64_t> sizes;
  sizes.reserve(matched.size());
  for (const auto &[index, section] : matched) {
    (void)index;
    sizes.push_back(section->section_size);
  }
  const auto sizeUnit = Util::getSizeUnit(sizes);
  Table->setColumnCount(3);
  Table->setHorizontalHeaderLabels(
      QStringList() << "Input Section"
                    << "Input File" << Util::getSizeHeader("Size", sizeUnit));

  Table->setRowCount(static_cast<int>(matched.size()));

  int row = 0;
  for (const auto &[index, section] : matched) {
    const QString sectionName =
        QString::fromStdString(MapData->getInputSectionNameFromID(
            static_cast<MapDataTypes::InputSectionIDType>(index)));
    auto *nameItem = new MapTableWidgetItem(sectionName, index);
    nameItem->setToolTip(sectionName);
    Table->setItem(row, 0, nameItem);

    const QString fileName =
        QString::fromStdString(MapData->getInputFileNameFromID(
            static_cast<MapDataTypes::InputTableIDType>(
                section->input_file_id)));
    auto *fileItem = new MapTableWidgetItem(fileName, index);
    fileItem->setToolTip(fileName);
    Table->setItem(row, 1, fileItem);

    auto *sizeItem = new MapTableWidgetLocaleItem(
        Options, section->section_size, row, 2, index);
    sizeItem->setText(
        Util::formatSize(section->section_size, sizeUnit, Options));
    sizeItem->setToolTip(
        Util::formatExactBytes(section->section_size, Options));
    Table->setItem(row, 2, sizeItem);
    ++row;
  }

  Table->setSortingEnabled(true);
}

void DMFX::MatchedInputSectionsTableView::handleInputSectionCellClick(int row,
                                                                      int) {
  if (!Table)
    return;

  auto *item = dynamic_cast<MapTableWidgetItem *>(Table->item(row, 0));
  if (!item)
    return;

  emit inputSectionSelected(
      static_cast<MapDataTypes::InputSectionIDType>(item->getTableDataID()));
}

#include <dm/Widgets/moc_MatchedInputSectionsTableView.cpp>
