//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QFile>
#include <QHeaderView>
#include <QVBoxLayout>
#include <dm/Core/MapData.h>
#include <dm/Support/Util.h>
#include <dm/Widgets/MapTableView.h>
#include <dm/Widgets/MapTableWidgetItem.h>
#include <dm/Widgets/MapTableWidgetLocaleItem.h>
#include <dm/Widgets/RulesTableData.h>
#include <dm/Widgets/RulesTableView.h>

using namespace DMFX;

DMFX::RulesTableView::RulesTableView(QWidget *parent, const MapConfig *,
                                     DMFX::DMFXInfo *, MapOptions *options,
                                     const DMFX::MapData *mapData)
    : QWidget(parent), MapData(mapData), Options(options) {}

bool DMFX::RulesTableView::prepareView(DMFXContext &) {
  setObjectName("RulesTableView");

  QFile styleFile(":/StyleSheets/tableview_dark.qss");
  if (styleFile.open(QFile::ReadOnly))
    setStyleSheet(QString::fromLatin1(styleFile.readAll().trimmed()));

  if (!Table) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    Table = new MapTableView(this);
    Table->setObjectName("RulesTable");
    Table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    Table->setSelectionBehavior(QAbstractItemView::SelectRows);
    Table->setSelectionMode(QAbstractItemView::SingleSelection);
    if (Table->horizontalHeader())
      Table->horizontalHeader()->setDefaultAlignment(Qt::AlignCenter |
                                                     Qt::AlignVCenter);
    layout->addWidget(Table);
    setLayout(layout);

    connect(Table, &QTableWidget::cellClicked, this,
            &DMFX::RulesTableView::handleRuleCellClick, Qt::UniqueConnection);
  }

  QStringList headers;
  headers << QString::fromStdString("Output Section")
          << QString::fromStdString("Rule")
          << QString::fromStdString("Matched Sections");
  Table->setColumnCount(headers.size());
  Table->setHorizontalHeaderLabels(headers);

  if (!MapData) {
    IsPrepared = true;
    return false;
  }

  // Use the same rule presenter as the headless dashboard exporter.
  // It groups rules once while preserving ordering, visibility and counts.
  RulesTableData data(*MapData);
  Table->setSortingEnabled(false);
  Table->clearContents();
  Table->setRowCount(static_cast<int>(data.getRows().size()));
  int row = 0;
  for (const auto &rule : data.getRows()) {
    auto *sectionItem = new MapTableWidgetItem(rule.outputSection, rule.id);
    sectionItem->setToolTip(rule.outputSection);
    Table->setItem(row, 0, sectionItem);
    auto *ruleItem = new MapTableWidgetItem(rule.rule, rule.id);
    ruleItem->setToolTip(rule.tooltip);
    Table->setItem(row, 1, ruleItem);
    auto *countItem = new MapTableWidgetLocaleItem(
        Options, rule.matchedSections, row, 2, rule.id);
    countItem->setToolTip(QString::number(rule.matchedSections));
    Table->setItem(row, 2, countItem);
    ++row;
  }
  Table->setSortingEnabled(true);

  IsPrepared = true;
  return row != 0;
}

bool DMFX::RulesTableView::filterRules(const QString &pattern) {
  if (!Table)
    return false;
  resetRulesFilter();
  if (pattern.isEmpty())
    return false;

  bool match = false;
  // Reuse the wildcard expression while still searching only rule text,
  // rather than output-section names or other columns.
  const Util::PatternMatcher matcher(pattern, Util::SearchMatchMode::Wildcard,
                                     Qt::CaseSensitive);
  for (int row = 0; row < Table->rowCount(); ++row) {
    const bool rowMatches = matcher.matchesRow(Table, row, 1, 1);
    Table->setRowHidden(row, !rowMatches);
    match = match || rowMatches;
  }
  return match;
}

void DMFX::RulesTableView::resetRulesFilter() {
  if (!Table)
    return;
  for (int row = 0; row < Table->rowCount(); ++row)
    Table->showRow(row);
}

void DMFX::RulesTableView::handleRuleCellClick(int row, int) {
  if (!Table)
    return;

  auto *item = dynamic_cast<MapTableWidgetItem *>(Table->item(row, 0));
  if (!item)
    return;

  emit ruleSelected(
      static_cast<MapDataTypes::RuleIDType>(item->getTableDataID()));
}

#include <dm/Widgets/moc_RulesTableView.cpp>
