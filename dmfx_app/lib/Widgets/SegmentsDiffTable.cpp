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
#include <dm/Widgets/SegmentsDiffTable.h>

using namespace DMFX;

namespace {

enum class NumericFormat {
  Decimal,
  Hex,
};

QString formatNumericValue(uint64_t value, NumericFormat format) {
  if (format == NumericFormat::Hex)
    return QString::fromStdString("0x") +
           QString::number(static_cast<qulonglong>(value), 16).toUpper();
  return QString::number(static_cast<qulonglong>(value));
}

QString formatNumericDiff(bool hasOld, uint64_t oldValue, bool hasNew,
                          uint64_t newValue, NumericFormat format) {
  const uint64_t effectiveOld = hasOld ? oldValue : 0;
  const uint64_t effectiveNew = hasNew ? newValue : 0;
  const QString value = formatNumericValue(effectiveNew >= effectiveOld
                                               ? effectiveNew - effectiveOld
                                               : effectiveOld - effectiveNew,
                                           format);
  return (effectiveNew >= effectiveOld ? "+" : "-") + value;
}

QString formatTransition(bool hasOld, const QString &oldValue, bool hasNew,
                         const QString &newValue) {
  const QString none = QString::fromUtf8("∅");
  return (hasOld ? oldValue : none) + QString::fromStdString(" -> ") +
         (hasNew ? newValue : none);
}

QTableWidgetItem *createTextItem(const QString &value,
                                 const QString &toolTip = QString()) {
  auto *item = new QTableWidgetItem(value);
  if (!toolTip.isEmpty())
    item->setToolTip(toolTip);
  return item;
}

QString formatSegmentName(bool has, const std::string &name, uint64_t index) {
  if (!has)
    return QString();
  if (!name.empty())
    return QString::fromStdString(name);
  return QString::fromStdString("Segment " + std::to_string(index + 1));
}

QString
formatSegmentLabel(const DMFX::SegmentsDiffTableData::SegmentEntry &entry) {
  if (entry.hasOld && entry.hasNew) {
    return QString::fromStdString("Old #") +
           QString::number(static_cast<qulonglong>(entry.oldIndex)) +
           QString::fromStdString(" / New #") +
           QString::number(static_cast<qulonglong>(entry.newIndex));
  }
  if (entry.hasOld)
    return QString::fromStdString("Old #") +
           QString::number(static_cast<qulonglong>(entry.oldIndex));
  return QString::fromStdString("New #") +
         QString::number(static_cast<qulonglong>(entry.newIndex));
}

QTableWidgetItem *createValueItem(bool present, uint64_t value,
                                  NumericFormat format) {
  if (!present)
    return new QTableWidgetItem();

  auto *item = new QTableWidgetItem(formatNumericValue(value, format));
  item->setToolTip(item->text());
  return item;
}

QTableWidgetItem *createStringDiffItem(bool hasOld, const QString &oldValue,
                                       bool hasNew, const QString &newValue,
                                       const QString &diffValue) {
  auto *item = new QTableWidgetItem(diffValue);
  item->setToolTip(formatTransition(hasOld, oldValue, hasNew, newValue));
  if (!hasOld && hasNew)
    item->setForeground(QBrush(QColor(102, 187, 106)));
  else if (hasOld && !hasNew)
    item->setForeground(QBrush(QColor(239, 83, 80)));
  else if (oldValue == newValue)
    item->setForeground(QBrush(QColor(189, 189, 189)));
  else
    item->setForeground(QBrush(QColor(255, 213, 79)));
  return item;
}

QTableWidgetItem *createNumericDiffItem(bool hasOld, uint64_t oldValue,
                                        bool hasNew, uint64_t newValue,
                                        NumericFormat format) {
  auto *item = new QTableWidgetItem(
      formatNumericDiff(hasOld, oldValue, hasNew, newValue, format));
  item->setToolTip(
      formatTransition(hasOld, formatNumericValue(oldValue, format), hasNew,
                       formatNumericValue(newValue, format)));

  const uint64_t effectiveOld = hasOld ? oldValue : 0;
  const uint64_t effectiveNew = hasNew ? newValue : 0;
  if (effectiveNew > effectiveOld)
    item->setForeground(QBrush(QColor(102, 187, 106)));
  else if (effectiveNew < effectiveOld)
    item->setForeground(QBrush(QColor(239, 83, 80)));
  else
    item->setForeground(QBrush(QColor(189, 189, 189)));
  return item;
}

QTableWidgetItem *createSizeValueItem(bool present, uint64_t value,
                                      Util::SizeUnit unit) {
  if (!present)
    return new QTableWidgetItem();

  auto *item = new QTableWidgetItem(Util::formatSize(value, unit));
  item->setToolTip(Util::formatExactBytes(value));
  return item;
}

QTableWidgetItem *createSizeDiffItem(bool hasOld, uint64_t oldValue,
                                     bool hasNew, uint64_t newValue,
                                     Util::SizeUnit unit) {
  const uint64_t effectiveOld = hasOld ? oldValue : 0;
  const uint64_t effectiveNew = hasNew ? newValue : 0;
  auto *item = new QTableWidgetItem(
      Util::formatSizeDelta(effectiveOld, effectiveNew, unit));
  item->setToolTip(
      Util::formatSizeDelta(effectiveOld, effectiveNew, Util::SizeUnit::Bytes) +
      QStringLiteral(" Bytes (") +
      (hasOld ? Util::formatExactBytes(oldValue) : QString::fromUtf8("∅")) +
      QStringLiteral(" -> ") +
      (hasNew ? Util::formatExactBytes(newValue) : QString::fromUtf8("∅")) +
      QStringLiteral(")"));
  if (effectiveNew > effectiveOld)
    item->setForeground(QBrush(QColor(102, 187, 106)));
  else if (effectiveNew < effectiveOld)
    item->setForeground(QBrush(QColor(239, 83, 80)));
  else
    item->setForeground(QBrush(QColor(189, 189, 189)));
  return item;
}

} // namespace

DMFX::SegmentsDiffTable::SegmentsDiffTable(const DMFX::MapData *oldMapData,
                                           const DMFX::MapData *newMapData,
                                           QWidget *parent)
    : QWidget(parent) {
  setObjectName("SegmentsDiffTable");

  TableData = std::make_unique<SegmentsDiffTableData>(oldMapData, newMapData);
  TableData->prepareSegmentsDiffData();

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

DMFX::SegmentsDiffTable::~SegmentsDiffTable() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SegmentsDiffTable\n";
#endif
}

void DMFX::SegmentsDiffTable::refresh() {
  if (!Table || !TableData)
    return;

  TableData->prepareSegmentsDiffData();
  const auto &entries = TableData->getEntries();
  std::vector<uint64_t> sizes;
  sizes.reserve(entries.size() * 6);
  for (const auto &entry : entries) {
    if (entry.hasOld) {
      sizes.push_back(entry.fileSize.oldValue);
      sizes.push_back(entry.memorySize.oldValue);
    }
    if (entry.hasNew) {
      sizes.push_back(entry.fileSize.newValue);
      sizes.push_back(entry.memorySize.newValue);
    }
    sizes.push_back(entry.fileSize.newValue >= entry.fileSize.oldValue
                        ? entry.fileSize.newValue - entry.fileSize.oldValue
                        : entry.fileSize.oldValue - entry.fileSize.newValue);
    sizes.push_back(entry.memorySize.newValue >= entry.memorySize.oldValue
                        ? entry.memorySize.newValue - entry.memorySize.oldValue
                        : entry.memorySize.oldValue -
                              entry.memorySize.newValue);
  }
  const auto sizeUnit = Util::getSizeUnit(sizes);

  Table->clear();
  Table->setColumnCount(12);
  Table->setRowCount(static_cast<int>(entries.size() * 3));
  Table->setHorizontalHeaderLabels(
      QStringList() << "Segment"
                    << "Build"
                    << "Name"
                    << "Type"
                    << "Virtual Address"
                    << "Physical Address"
                    << "Offset"
                    << "Permissions"
                    << Util::getSizeHeader("File Size", sizeUnit)
                    << Util::getSizeHeader("Memory Size", sizeUnit)
                    << "Alignment"
                    << "Output Sections");
  Table->verticalHeader()->setVisible(false);

  for (int row = 0; row < Table->rowCount(); ++row)
    Table->setRowHeight(row, Table->verticalHeader()->defaultSectionSize());

  for (int entryIndex = 0; entryIndex < static_cast<int>(entries.size());
       ++entryIndex) {
    const auto &entry = entries[static_cast<size_t>(entryIndex)];
    const int baseRow = entryIndex * 3;

    const QString oldName =
        formatSegmentName(entry.hasOld, entry.name.oldValue, entry.oldIndex);
    const QString newName =
        formatSegmentName(entry.hasNew, entry.name.newValue, entry.newIndex);

    const QString segmentToolTip =
        (entry.hasOld ? oldName : newName) + QString::fromStdString("\n") +
        QString::fromStdString(entry.hasOld ? entry.type.oldValue
                                            : entry.type.newValue);
    auto *segmentItem =
        createTextItem(formatSegmentLabel(entry), segmentToolTip);
    Table->setItem(baseRow, 0, segmentItem);
    Table->setSpan(baseRow, 0, 3, 1);

    Table->setItem(baseRow, 1, createTextItem("Old"));
    Table->setItem(baseRow + 1, 1, createTextItem("New"));
    Table->setItem(baseRow + 2, 1, createTextItem("Diff"));

    const QString oldType = QString::fromStdString(entry.type.oldValue);
    const QString newType = QString::fromStdString(entry.type.newValue);
    const QString oldPermissions =
        QString::fromStdString(entry.permissions.oldValue);
    const QString newPermissions =
        QString::fromStdString(entry.permissions.newValue);
    const QString oldOutputSections =
        QString::fromStdString(entry.outputSections.oldValue);
    const QString newOutputSections =
        QString::fromStdString(entry.outputSections.newValue);

    Table->setItem(baseRow, 2, createTextItem(oldName, oldName));
    Table->setItem(baseRow + 1, 2, createTextItem(newName, newName));
    Table->setItem(
        baseRow + 2, 2,
        createStringDiffItem(entry.hasOld, oldName, entry.hasNew, newName,
                             QString::fromStdString(entry.name.diffValue)));

    Table->setItem(baseRow, 3, createTextItem(oldType, oldType));
    Table->setItem(baseRow + 1, 3, createTextItem(newType, newType));
    Table->setItem(
        baseRow + 2, 3,
        createStringDiffItem(entry.hasOld, oldType, entry.hasNew, newType,
                             QString::fromStdString(entry.type.diffValue)));

    Table->setItem(baseRow, 4,
                   createValueItem(entry.hasOld, entry.virtualAddress.oldValue,
                                   NumericFormat::Hex));
    Table->setItem(baseRow + 1, 4,
                   createValueItem(entry.hasNew, entry.virtualAddress.newValue,
                                   NumericFormat::Hex));
    Table->setItem(
        baseRow + 2, 4,
        createNumericDiffItem(entry.hasOld, entry.virtualAddress.oldValue,
                              entry.hasNew, entry.virtualAddress.newValue,
                              NumericFormat::Hex));

    Table->setItem(baseRow, 5,
                   createValueItem(entry.hasOld, entry.physicalAddress.oldValue,
                                   NumericFormat::Hex));
    Table->setItem(baseRow + 1, 5,
                   createValueItem(entry.hasNew, entry.physicalAddress.newValue,
                                   NumericFormat::Hex));
    Table->setItem(
        baseRow + 2, 5,
        createNumericDiffItem(entry.hasOld, entry.physicalAddress.oldValue,
                              entry.hasNew, entry.physicalAddress.newValue,
                              NumericFormat::Hex));

    Table->setItem(baseRow, 6,
                   createValueItem(entry.hasOld, entry.segmentOffset.oldValue,
                                   NumericFormat::Hex));
    Table->setItem(baseRow + 1, 6,
                   createValueItem(entry.hasNew, entry.segmentOffset.newValue,
                                   NumericFormat::Hex));
    Table->setItem(baseRow + 2, 6,
                   createNumericDiffItem(
                       entry.hasOld, entry.segmentOffset.oldValue, entry.hasNew,
                       entry.segmentOffset.newValue, NumericFormat::Hex));

    Table->setItem(baseRow, 7, createTextItem(oldPermissions, oldPermissions));
    Table->setItem(baseRow + 1, 7,
                   createTextItem(newPermissions, newPermissions));
    Table->setItem(baseRow + 2, 7,
                   createStringDiffItem(
                       entry.hasOld, oldPermissions, entry.hasNew,
                       newPermissions,
                       QString::fromStdString(entry.permissions.diffValue)));

    Table->setItem(
        baseRow, 8,
        createSizeValueItem(entry.hasOld, entry.fileSize.oldValue, sizeUnit));
    Table->setItem(
        baseRow + 1, 8,
        createSizeValueItem(entry.hasNew, entry.fileSize.newValue, sizeUnit));
    Table->setItem(baseRow + 2, 8,
                   createSizeDiffItem(entry.hasOld, entry.fileSize.oldValue,
                                      entry.hasNew, entry.fileSize.newValue,
                                      sizeUnit));

    Table->setItem(
        baseRow, 9,
        createSizeValueItem(entry.hasOld, entry.memorySize.oldValue, sizeUnit));
    Table->setItem(
        baseRow + 1, 9,
        createSizeValueItem(entry.hasNew, entry.memorySize.newValue, sizeUnit));
    Table->setItem(baseRow + 2, 9,
                   createSizeDiffItem(entry.hasOld, entry.memorySize.oldValue,
                                      entry.hasNew, entry.memorySize.newValue,
                                      sizeUnit));

    Table->setItem(baseRow, 10,
                   createValueItem(entry.hasOld, entry.alignment.oldValue,
                                   NumericFormat::Hex));
    Table->setItem(baseRow + 1, 10,
                   createValueItem(entry.hasNew, entry.alignment.newValue,
                                   NumericFormat::Hex));
    Table->setItem(baseRow + 2, 10,
                   createNumericDiffItem(entry.hasOld, entry.alignment.oldValue,
                                         entry.hasNew, entry.alignment.newValue,
                                         NumericFormat::Hex));

    Table->setItem(baseRow, 11,
                   createTextItem(oldOutputSections, oldOutputSections));
    Table->setItem(baseRow + 1, 11,
                   createTextItem(newOutputSections, newOutputSections));
    Table->setItem(baseRow + 2, 11,
                   createStringDiffItem(
                       entry.hasOld, oldOutputSections, entry.hasNew,
                       newOutputSections,
                       QString::fromStdString(entry.outputSections.diffValue)));
  }

  Table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  Table->horizontalHeader()->setStretchLastSection(false);
  Table->resizeRowsToContents();
}
