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
#include <dm/Widgets/MapTableView.h>
#include <dm/Widgets/OutputSectionDiffTable.h>
#include <limits>

using namespace DMFX;

namespace {

class SectionSizeItem : public QTableWidgetItem {
public:
  SectionSizeItem(const QString &text, const QString &tooltip,
                  uint64_t magnitude, bool negative = false)
      : QTableWidgetItem(text), Magnitude(magnitude), Negative(negative) {
    if (!tooltip.isEmpty())
      setToolTip(tooltip);
  }

  bool operator<(const QTableWidgetItem &other) const override {
    const auto *otherItem = dynamic_cast<const SectionSizeItem *>(&other);
    if (!otherItem)
      return QTableWidgetItem::operator<(other);
    if (Negative != otherItem->Negative)
      return Negative;
    return Negative ? Magnitude > otherItem->Magnitude
                    : Magnitude < otherItem->Magnitude;
  }

private:
  uint64_t Magnitude = 0;
  bool Negative = false;
};

QString formatHexValue(uint64_t value) {
  return QString::fromStdString("0x") +
         QString::number(static_cast<qulonglong>(value), 16).toUpper();
}

QColor getSymbolDiffColor(DMFX::MapData::SymbolDiffKind kind) {
  switch (kind) {
  case DMFX::MapData::SymbolDiffKind::Added:
    return QColor(102, 187, 106);
  case DMFX::MapData::SymbolDiffKind::Removed:
    return QColor(239, 83, 80);
  case DMFX::MapData::SymbolDiffKind::Modified:
    return QColor(255, 213, 79);
  }
  return QColor(189, 189, 189);
}

QString getSymbolDiffLabel(DMFX::MapData::SymbolDiffKind kind) {
  switch (kind) {
  case DMFX::MapData::SymbolDiffKind::Added:
    return QString::fromStdString("Added");
  case DMFX::MapData::SymbolDiffKind::Removed:
    return QString::fromStdString("Removed");
  case DMFX::MapData::SymbolDiffKind::Modified:
    return QString::fromStdString("Modified");
  }
  return QString();
}

QTableWidgetItem *createItem(const QString &text,
                             const QString &tooltip = QString()) {
  auto *item = new QTableWidgetItem(text);
  if (!tooltip.isEmpty())
    item->setToolTip(tooltip);
  return item;
}

} // namespace

OutputSectionDiffTable::OutputSectionDiffTable(const DMFX::MapData *oldMapData,
                                               const DMFX::MapData *newMapData,
                                               QWidget *parent)
    : QWidget(parent) {
  setObjectName("OutputSectionDiffTable");

  TableData =
      std::make_unique<OutputSectionDiffTableData>(oldMapData, newMapData);
  TableData->prepareOutputSectionDiffData();

  QFile styleFile(":/StyleSheets/tableview_dark.qss");
  if (styleFile.open(QFile::ReadOnly))
    setStyleSheet(QString::fromLatin1(styleFile.readAll().trimmed()));

  auto *layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);

  SectionsTable = new MapTableView(this);
  SectionsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
  SectionsTable->setSelectionMode(QAbstractItemView::SingleSelection);
  SectionsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
  SectionsTable->setSortingEnabled(false);
  if (SectionsTable->horizontalHeader())
    SectionsTable->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft |
                                                           Qt::AlignVCenter);
  layout->addWidget(SectionsTable, 1);

  SymbolsTable = new MapTableView(this);
  SymbolsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
  SymbolsTable->setSelectionMode(QAbstractItemView::NoSelection);
  SymbolsTable->setSortingEnabled(false);
  if (SymbolsTable->horizontalHeader())
    SymbolsTable->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft |
                                                          Qt::AlignVCenter);
  layout->addWidget(SymbolsTable, 1);

  QObject::connect(
      SectionsTable, &MapTableView::cellClicked, this,
      [this](int row, int) { refreshSymbolTableForSectionRow(row); });

  setLayout(layout);
  refresh();
}

OutputSectionDiffTable::~OutputSectionDiffTable() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying OutputSectionDiffTable\n";
#endif
}

int OutputSectionDiffTable::getSectionDataIndexForRow(int row) const {
  if (!SectionsTable || row < 0 || row >= SectionsTable->rowCount())
    return -1;
  const auto *item = SectionsTable->item(row, 0);
  if (!item)
    return -1;
  bool valid = false;
  const auto index = item->data(Qt::UserRole).toULongLong(&valid);
  if (!valid || index > static_cast<uint64_t>(std::numeric_limits<int>::max()))
    return -1;
  return static_cast<int>(index);
}

void OutputSectionDiffTable::refresh() {
  if (!TableData || !SectionsTable || !SymbolsTable)
    return;

  TableData->prepareOutputSectionDiffData();
  const auto &sections = TableData->getSectionEntries();
  std::vector<uint64_t> sectionSizes;
  sectionSizes.reserve(sections.size() * 3);
  for (const auto &section : sections) {
    if (section.has_old_section)
      sectionSizes.push_back(section.old_section_size);
    if (section.has_new_section)
      sectionSizes.push_back(section.new_section_size);
    sectionSizes.push_back(
        section.new_section_size >= section.old_section_size
            ? section.new_section_size - section.old_section_size
            : section.old_section_size - section.new_section_size);
  }
  const auto sectionSizeUnit = Util::getSizeUnit(sectionSizes);

  SectionsTable->setSortingEnabled(false);
  SectionsTable->clearContents();
  SectionsTable->setRowCount(static_cast<int>(sections.size()));
  SectionsTable->setColumnCount(4);
  SectionsTable->setHorizontalHeaderLabels(
      QStringList() << "Section"
                    << Util::getSizeHeader("Old Size", sectionSizeUnit)
                    << Util::getSizeHeader("New Size", sectionSizeUnit)
                    << Util::getSizeHeader("Delta", sectionSizeUnit));

  for (int row = 0; row < static_cast<int>(sections.size()); ++row) {
    const auto &entry = sections[static_cast<size_t>(row)];
    const QString sectionName = QString::fromStdString(entry.section_name);
    auto *sectionItem = createItem(sectionName, sectionName);
    sectionItem->setData(Qt::UserRole, static_cast<qulonglong>(entry.index));
    SectionsTable->setItem(row, 0, sectionItem);

    const QString oldSize =
        entry.has_old_section
            ? Util::formatSize(entry.old_section_size, sectionSizeUnit)
            : QString::fromUtf8("∅");
    const QString newSize =
        entry.has_new_section
            ? Util::formatSize(entry.new_section_size, sectionSizeUnit)
            : QString::fromUtf8("∅");
    SectionsTable->setItem(
        row, 1,
        new SectionSizeItem(oldSize,
                            entry.has_old_section
                                ? Util::formatExactBytes(entry.old_section_size)
                                : QString::fromUtf8("∅"),
                            entry.old_section_size));
    SectionsTable->setItem(
        row, 2,
        new SectionSizeItem(newSize,
                            entry.has_new_section
                                ? Util::formatExactBytes(entry.new_section_size)
                                : QString::fromUtf8("∅"),
                            entry.new_section_size));

    const bool reduction = entry.new_section_size < entry.old_section_size;
    const uint64_t deltaMagnitude =
        reduction ? entry.old_section_size - entry.new_section_size
                  : entry.new_section_size - entry.old_section_size;
    auto *deltaItem = new SectionSizeItem(
        Util::formatSizeDelta(entry.old_section_size, entry.new_section_size,
                              sectionSizeUnit),
        Util::formatSizeDelta(entry.old_section_size, entry.new_section_size,
                              Util::SizeUnit::Bytes) +
            QStringLiteral(" Bytes (") +
            Util::formatExactBytes(entry.old_section_size) +
            QStringLiteral(" -> ") +
            Util::formatExactBytes(entry.new_section_size) +
            QStringLiteral(")"),
        deltaMagnitude, reduction);
    if (entry.new_section_size > entry.old_section_size)
      deltaItem->setForeground(QBrush(QColor(102, 187, 106)));
    else if (entry.new_section_size < entry.old_section_size)
      deltaItem->setForeground(QBrush(QColor(239, 83, 80)));
    else
      deltaItem->setForeground(QBrush(QColor(189, 189, 189)));
    SectionsTable->setItem(row, 3, deltaItem);
  }

  SectionsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  SectionsTable->horizontalHeader()->setStretchLastSection(false);
  SectionsTable->resizeRowsToContents();
  SectionsTable->setSortingEnabled(true);
  SectionsTable->horizontalHeader()->setSortIndicator(1, Qt::DescendingOrder);
  SectionsTable->sortItems(1, Qt::DescendingOrder);

  if (!sections.empty()) {
    SectionsTable->selectRow(0);
    refreshSymbolTableForSectionRow(0);
  } else {
    CurrentSymbols.clear();
    SymbolsTable->clearContents();
    SymbolsTable->setRowCount(0);
    SymbolsTable->setColumnCount(0);
  }
}

void OutputSectionDiffTable::refreshSymbolTableForSectionRow(int row) {
  if (!TableData || !SymbolsTable)
    return;

  const int sectionDataIndex = getSectionDataIndexForRow(row);
  if (sectionDataIndex < 0) {
    CurrentSymbols.clear();
    SymbolsTable->clearContents();
    SymbolsTable->setRowCount(0);
    SymbolsTable->setColumnCount(0);
    return;
  }

  CurrentSymbols =
      TableData->getSymbolsForSection(static_cast<size_t>(sectionDataIndex));

  refreshSymbolTable();
}

void OutputSectionDiffTable::refreshSymbolTable() {
  if (!SymbolsTable)
    return;

  const auto &symbols = CurrentSymbols;

  std::vector<uint64_t> symbolSizes;
  symbolSizes.reserve(symbols.size() * 2);
  for (const auto &symbol : symbols) {
    if (symbol.has_old_symbol)
      symbolSizes.push_back(symbol.old_symbol_size);
    if (symbol.has_new_symbol)
      symbolSizes.push_back(symbol.new_symbol_size);
  }
  const auto symbolSizeUnit = Util::getSizeUnit(symbolSizes);

  SymbolsTable->clearContents();
  SymbolsTable->setRowCount(static_cast<int>(symbols.size()));
  SymbolsTable->setColumnCount(8);
  SymbolsTable->setHorizontalHeaderLabels(
      QStringList() << "Status"
                    << "Symbol"
                    << "Archive"
                    << "Object"
                    << "Type"
                    << "Value" << Util::getSizeHeader("Size", symbolSizeUnit)
                    << "Section");

  for (int symbolRow = 0; symbolRow < static_cast<int>(symbols.size());
       ++symbolRow) {
    const auto &symbol = symbols[static_cast<size_t>(symbolRow)];

    auto *statusItem = createItem(getSymbolDiffLabel(symbol.kind));
    statusItem->setForeground(QBrush(getSymbolDiffColor(symbol.kind)));
    SymbolsTable->setItem(symbolRow, 0, statusItem);

    const QString symbolName = QString::fromStdString(symbol.symbol_name);
    SymbolsTable->setItem(symbolRow, 1, createItem(symbolName, symbolName));

    const QString archive = QString::fromStdString(symbol.archive_name);
    const QString object = QString::fromStdString(symbol.object_name);
    SymbolsTable->setItem(symbolRow, 2, createItem(archive, archive));
    SymbolsTable->setItem(symbolRow, 3, createItem(object, object));
    SymbolsTable->setItem(
        symbolRow, 4,
        createItem(QString::fromStdString(symbol.symbol_type),
                   QString::fromStdString(symbol.symbol_type)));

    QString value;
    if (symbol.has_old_symbol && symbol.has_new_symbol) {
      value = formatHexValue(symbol.old_symbol_value) +
              QString::fromStdString(" -> ") +
              formatHexValue(symbol.new_symbol_value);
    } else if (symbol.has_old_symbol) {
      value = formatHexValue(symbol.old_symbol_value);
    } else if (symbol.has_new_symbol) {
      value = formatHexValue(symbol.new_symbol_value);
    }
    SymbolsTable->setItem(symbolRow, 5, createItem(value, value));

    QString size;
    QString sizeToolTip;
    if (symbol.has_old_symbol && symbol.has_new_symbol) {
      size = Util::formatSize(symbol.old_symbol_size, symbolSizeUnit) +
             QStringLiteral(" -> ") +
             Util::formatSize(symbol.new_symbol_size, symbolSizeUnit);
      sizeToolTip = Util::formatExactBytes(symbol.old_symbol_size) +
                    QStringLiteral(" -> ") +
                    Util::formatExactBytes(symbol.new_symbol_size);
    } else if (symbol.has_old_symbol) {
      size = Util::formatSize(symbol.old_symbol_size, symbolSizeUnit);
      sizeToolTip = Util::formatExactBytes(symbol.old_symbol_size);
    } else if (symbol.has_new_symbol) {
      size = Util::formatSize(symbol.new_symbol_size, symbolSizeUnit);
      sizeToolTip = Util::formatExactBytes(symbol.new_symbol_size);
    }
    SymbolsTable->setItem(symbolRow, 6, createItem(size, sizeToolTip));

    QString section;
    if (symbol.has_old_symbol && symbol.has_new_symbol) {
      section = QString::fromStdString(symbol.old_output_section_name) +
                QString::fromStdString(" -> ") +
                QString::fromStdString(symbol.new_output_section_name);
    } else if (symbol.has_old_symbol) {
      section = QString::fromStdString(symbol.old_output_section_name);
    } else if (symbol.has_new_symbol) {
      section = QString::fromStdString(symbol.new_output_section_name);
    }
    SymbolsTable->setItem(symbolRow, 7, createItem(section, section));
  }

  SymbolsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  SymbolsTable->horizontalHeader()->setStretchLastSection(false);
  SymbolsTable->resizeRowsToContents();
}
