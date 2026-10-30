//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QAbstractItemView>
#include <QBrush>
#include <QColor>
#include <QFile>
#include <QHeaderView>
#include <QTabWidget>
#include <QVBoxLayout>
#include <dm/Support/Util.h>
#include <dm/Widgets/ELFDiffTable.h>
#include <dm/Widgets/MapTableView.h>

using namespace DMFX;

namespace {

QString displayNamedFieldValue(const std::string &field,
                               const std::string &value, uint64_t number) {
  QString text = QString::fromStdString(value);
  if (field != "Type" && field != "Flags")
    return text;
  const QString suffix = QStringLiteral(" (%1)").arg(number);
  if (text.endsWith(suffix))
    text.chop(suffix.size());
  return text;
}

QTableWidgetItem *createItem(const QString &value) {
  auto *item = new QTableWidgetItem(value);
  item->setToolTip(value);
  item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
  return item;
}

void applyChangedForeground(QTableWidgetItem *item, bool sizeReduction) {
  if (!item)
    return;
  const QColor color =
      sizeReduction ? QColor(102, 187, 106) : QColor(255, 213, 79);
  item->setForeground(QBrush(color));
}

MapTableView *createTable(QWidget *parent) {
  auto *table = new MapTableView(parent);
  table->setEditTriggers(QAbstractItemView::NoEditTriggers);
  table->setSelectionMode(QAbstractItemView::NoSelection);
  table->setSortingEnabled(false);
  table->setAlternatingRowColors(false);
  table->setWordWrap(true);
  if (table->horizontalHeader())
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft |
                                                   Qt::AlignVCenter);
  return table;
}

void configureColumnWidths(MapTableView *table) {
  auto *header = table->horizontalHeader();
  header->setSectionResizeMode(QHeaderView::Stretch);
  header->setStretchLastSection(false);
}

} // namespace

DMFX::ELFDiffTable::ELFDiffTable(const DMFX::MapData *oldMapData,
                                 const DMFX::MapData *newMapData,
                                 QWidget *parent)
    : QWidget(parent) {
  setObjectName("ELFDiffTable");

  TableData = std::make_unique<ELFDiffTableData>(oldMapData, newMapData);

  QFile styleFile(":/StyleSheets/tableview_dark.qss");
  if (styleFile.open(QFile::ReadOnly))
    setStyleSheet(QString::fromLatin1(styleFile.readAll().trimmed()));

  auto *layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);

  TabWidget = new QTabWidget(this);
  OutputSectionsTable = createTable(TabWidget);
  ProgramHeadersTable = createTable(TabWidget);
  SymbolsTable = createTable(TabWidget);
  TabWidget->addTab(OutputSectionsTable, "Output Sections");
  TabWidget->addTab(ProgramHeadersTable, "Program Headers");
  TabWidget->addTab(SymbolsTable, "Symbols");
  connect(TabWidget, &QTabWidget::currentChanged, this,
          [this](int) { refreshCurrentTab(); });
  layout->addWidget(TabWidget);

  setLayout(layout);
  refresh();
}

DMFX::ELFDiffTable::~ELFDiffTable() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying ELFDiffTable\n";
#endif
}

void DMFX::ELFDiffTable::refresh() {
  if (!TableData)
    return;

  TableData->prepareELFDiffData();
  OutputSectionsTableNeedsRefresh = true;
  ProgramHeadersTableNeedsRefresh = true;
  SymbolsTableNeedsRefresh = true;
  refreshCurrentTab();
}

bool DMFX::ELFDiffTable::hasData() const {
  return TableData && TableData->hasData();
}

void DMFX::ELFDiffTable::refreshCurrentTab() {
  if (!TabWidget)
    return;

  QWidget *currentWidget = TabWidget->currentWidget();
  if (currentWidget == OutputSectionsTable && OutputSectionsTableNeedsRefresh) {
    refreshTable(OutputSectionsTable,
                 ELFDiffTableData::Category::OutputSections);
    OutputSectionsTableNeedsRefresh = false;
  } else if (currentWidget == ProgramHeadersTable &&
             ProgramHeadersTableNeedsRefresh) {
    refreshTable(ProgramHeadersTable,
                 ELFDiffTableData::Category::ProgramHeaders);
    ProgramHeadersTableNeedsRefresh = false;
  } else if (currentWidget == SymbolsTable && SymbolsTableNeedsRefresh) {
    refreshTable(SymbolsTable, ELFDiffTableData::Category::Symbols);
    SymbolsTableNeedsRefresh = false;
  }
}

void DMFX::ELFDiffTable::refreshTable(MapTableView *table,
                                      ELFDiffTableData::Category category) {
  if (!table || !TableData)
    return;

  const auto &entries = TableData->getEntries(category);
  std::vector<uint64_t> sizes;
  for (const auto &entry : entries) {
    if (!entry.sizeField)
      continue;
    if (entry.hasOldNumericValue)
      sizes.push_back(entry.oldNumericValue);
    if (entry.hasNewNumericValue)
      sizes.push_back(entry.newNumericValue);
  }
  const auto sizeUnit = Util::getSizeUnit(sizes);
  table->clearContents();
  table->clearSpans();
  table->setRowCount(static_cast<int>(entries.size()));
  table->setColumnCount(4);
  table->setHorizontalHeaderLabels(QStringList() << "Name"
                                                 << "Field"
                                                 << "Old ELF"
                                                 << "New ELF");

  for (int row = 0; row < static_cast<int>(entries.size());) {
    const int groupStart = row;
    const auto recordGroup =
        entries[static_cast<size_t>(groupStart)].recordGroup;
    const std::string &record = entries[static_cast<size_t>(groupStart)].record;

    do {
      const auto &entry = entries[static_cast<size_t>(row)];
      const QString field =
          entry.sizeField ? Util::getSizeHeader(
                                QString::fromStdString(entry.field), sizeUnit)
                          : QString::fromStdString(entry.field);
      const QString oldValue =
          entry.sizeField && entry.hasOldNumericValue
              ? Util::formatSize(entry.oldNumericValue, sizeUnit)
              : displayNamedFieldValue(entry.field, entry.oldValue,
                                       entry.oldNumericValue);
      const QString newValue =
          entry.sizeField && entry.hasNewNumericValue
              ? Util::formatSize(entry.newNumericValue, sizeUnit)
              : displayNamedFieldValue(entry.field, entry.newValue,
                                       entry.newNumericValue);
      auto *fieldItem = createItem(field);
      auto *oldItem = createItem(oldValue);
      auto *newItem = createItem(newValue);
      if (entry.sizeField && entry.hasOldNumericValue)
        oldItem->setToolTip(Util::formatExactBytes(entry.oldNumericValue));
      if (entry.sizeField && entry.hasNewNumericValue)
        newItem->setToolTip(Util::formatExactBytes(entry.newNumericValue));

      if (entry.changed) {
        applyChangedForeground(fieldItem, entry.sizeReduction);
        applyChangedForeground(oldItem, entry.sizeReduction);
        applyChangedForeground(newItem, entry.sizeReduction);
      }

      table->setItem(row, 1, fieldItem);
      table->setItem(row, 2, oldItem);
      table->setItem(row, 3, newItem);
      ++row;
    } while (row < static_cast<int>(entries.size()) &&
             entries[static_cast<size_t>(row)].recordGroup == recordGroup);

    auto *recordItem = createItem(QString::fromStdString(record));
    recordItem->setTextAlignment(Qt::AlignLeft | Qt::AlignTop);
    table->setItem(groupStart, 0, recordItem);

    const int groupSize = row - groupStart;
    if (groupSize > 1)
      table->setSpan(groupStart, 0, groupSize, 1);
  }

  configureColumnWidths(table);
  table->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
  table->resizeRowsToContents();
}
