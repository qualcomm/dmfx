//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QAbstractItemView>
#include <QBrush>
#include <QColor>
#include <QFile>
#include <QHeaderView>
#include <QVBoxLayout>
#include <dm/Support/Util.h>
#include <dm/Widgets/BuildSizeDiffTable.h>
#include <dm/Widgets/BuildSizeDiffTableData.h>
#include <dm/Widgets/MapTableView.h>

using namespace DMFX;

namespace {

class BuildSizeDiffTableItem : public QTableWidgetItem {
public:
  BuildSizeDiffTableItem(uint64_t value, Util::SizeUnit unit)
      : QTableWidgetItem(Util::formatSize(value, unit)), Value(value) {
    setData(Qt::EditRole, static_cast<qulonglong>(value));
    setToolTip(Util::formatExactBytes(value));
  }

  bool operator<(const QTableWidgetItem &other) const override {
    const auto *otherItem =
        dynamic_cast<const BuildSizeDiffTableItem *>(&other);
    if (!otherItem)
      return QTableWidgetItem::operator<(other);
    return Value < otherItem->Value;
  }

private:
  uint64_t Value = 0;
};

QTableWidgetItem *createDeltaItem(uint64_t oldValue, uint64_t newValue,
                                  Util::SizeUnit unit) {
  auto *item =
      new QTableWidgetItem(Util::formatSizeDelta(oldValue, newValue, unit));
  item->setToolTip(
      Util::formatSizeDelta(oldValue, newValue, Util::SizeUnit::Bytes) +
      QStringLiteral(" Bytes (") + Util::formatExactBytes(oldValue) +
      QStringLiteral(" -> ") + Util::formatExactBytes(newValue) +
      QStringLiteral(")"));
  if (newValue > oldValue)
    item->setForeground(QBrush(QColor(239, 83, 80)));
  else if (newValue < oldValue)
    item->setForeground(QBrush(QColor(102, 187, 106)));
  else
    item->setForeground(QBrush(QColor(189, 189, 189)));
  return item;
}

} // namespace

DMFX::BuildSizeDiffTable::BuildSizeDiffTable(const DMFX::MapData *oldMapData,
                                             const DMFX::MapData *newMapData,
                                             QWidget *parent)
    : QWidget(parent) {
  setObjectName("BuildSizeDiffTable");

  TableData = std::make_unique<BuildSizeDiffTableData>(oldMapData, newMapData);
  TableData->prepareBuildSizeDiffData();

  QFile styleFile(":/StyleSheets/tableview_dark.qss");
  if (styleFile.open(QFile::ReadOnly))
    setStyleSheet(QString::fromLatin1(styleFile.readAll().trimmed()));

  auto *layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);

  Table = new MapTableView(this);
  Table->setEditTriggers(QAbstractItemView::NoEditTriggers);
  Table->setSelectionMode(QAbstractItemView::NoSelection);
  Table->setSortingEnabled(false);
  if (Table->horizontalHeader())
    Table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft |
                                                   Qt::AlignVCenter);
  layout->addWidget(Table);

  setLayout(layout);
  refresh();
}

DMFX::BuildSizeDiffTable::~BuildSizeDiffTable() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying BuildSizeDiffTable\n";
#endif
}

void DMFX::BuildSizeDiffTable::refresh() {
  if (!Table || !TableData)
    return;

  TableData->prepareBuildSizeDiffData();
  const auto &entries = TableData->getEntries();

  std::vector<uint64_t> sizes;
  sizes.reserve(entries.size() * 3);
  for (const auto &entry : entries) {
    sizes.push_back(entry.oldValue);
    sizes.push_back(entry.newValue);
    sizes.push_back(entry.newValue >= entry.oldValue
                        ? entry.newValue - entry.oldValue
                        : entry.oldValue - entry.newValue);
  }
  const auto sizeUnit = Util::getSizeUnit(sizes);

  QStringList headers;
  for (const auto &entry : entries)
    headers << Util::getSizeHeader(QString::fromStdString(entry.label),
                                   sizeUnit);

  Table->clearContents();
  Table->setRowCount(3);
  Table->setColumnCount(static_cast<int>(entries.size()));
  Table->setHorizontalHeaderLabels(headers);
  Table->setVerticalHeaderLabels(QStringList() << "Old"
                                               << "New"
                                               << "Delta");

  for (int column = 0; column < static_cast<int>(entries.size()); ++column) {
    const auto &entry = entries[static_cast<size_t>(column)];
    Table->setItem(0, column,
                   new BuildSizeDiffTableItem(entry.oldValue, sizeUnit));
    Table->setItem(1, column,
                   new BuildSizeDiffTableItem(entry.newValue, sizeUnit));
    Table->setItem(2, column,
                   createDeltaItem(entry.oldValue, entry.newValue, sizeUnit));
  }

  Table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  Table->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
  Table->resizeRowsToContents();
}
