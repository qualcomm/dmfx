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
#include <dm/Widgets/PaddingTableView.h>

using namespace DMFX;

namespace {

class NumericTableWidgetItem : public MapTableWidgetItem {
public:
  NumericTableWidgetItem(uint64_t value, bool hexValue)
      : MapTableWidgetItem(""), Value(value), Hex(hexValue) {
    if (Hex)
      setText(QString::fromStdString("0x") + QString::number(value, 16));
    else
      setText(QString::number(value));
    setData(Qt::EditRole, static_cast<qulonglong>(value));
  }

  bool operator<(const QTableWidgetItem &other) const override {
    auto *otherItem = dynamic_cast<const NumericTableWidgetItem *>(&other);
    if (!otherItem)
      return MapTableWidgetItem::operator<(other);
    return Value < otherItem->Value;
  }

private:
  uint64_t Value = 0;
  bool Hex = false;
};

} // namespace

DMFX::PaddingTableView::PaddingTableView(QWidget *parent, const MapConfig *,
                                         DMFX::DMFXInfo *, MapOptions *options,
                                         const DMFX::MapData *mapData)
    : QWidget(parent), MapData(mapData), Options(options) {}

bool DMFX::PaddingTableView::prepareView(DMFXContext &) {
  setObjectName("PaddingTableView");

  QFile styleFile(":/StyleSheets/tableview_dark.qss");
  if (styleFile.open(QFile::ReadOnly))
    setStyleSheet(QString::fromLatin1(styleFile.readAll().trimmed()));

  if (!Table) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    Table = new MapTableView(this);
    Table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    Table->setSelectionBehavior(QAbstractItemView::SelectRows);
    Table->setSelectionMode(QAbstractItemView::SingleSelection);
    Table->setSortingEnabled(true);
    if (Table->horizontalHeader())
      Table->horizontalHeader()->setDefaultAlignment(Qt::AlignCenter |
                                                     Qt::AlignVCenter);
    layout->addWidget(Table);

    SummaryLabel = new QLabel(this);
    SummaryLabel->setObjectName("PaddingTableSummaryLabel");
    SummaryLabel->setText(
        QString::fromStdString("Records: 0 | Total Padding: 0 Bytes"));
    layout->addWidget(SummaryLabel);

    setLayout(layout);
  }

  IsPrepared = true;
  updateTableForSelection();
  return true;
}

void DMFX::PaddingTableView::showPaddingsFromOutputSectionIDs(
    const std::unordered_set<MapDataTypes::OutputSectionIDType>
        &outputSectionIDs) {
  SelectedOutputSectionIDs = outputSectionIDs;
  if (!IsPrepared)
    return;
  updateTableForSelection();
}

QString DMFX::PaddingTableView::getOutputSectionDisplayName(
    MapDataTypes::OutputSectionIDType outputSectionID) const {
  const auto &sections = MapData->getOutputSectionVector();
  if (outputSectionID >= sections.size())
    return QString::fromStdString("<invalid>");

  const auto *section = sections[outputSectionID];
  if (!section)
    return QString::fromStdString("<null>");

  return QString::fromStdString(
      MapData->getStringFromId(section->output_section_name_id));
}

void DMFX::PaddingTableView::updateTableForSelection() {
  if (!Table)
    return;

  Table->setSortingEnabled(false);
  Table->clearContents();

  const auto &paddings = MapData->getOutputSectionPaddingVector();

  size_t visiblePaddingCount = 0;
  uint64_t totalPaddingBytes = 0;
  std::vector<uint64_t> paddingSizes;
  for (const auto &padding : paddings) {
    if (!SelectedOutputSectionIDs.empty() &&
        SelectedOutputSectionIDs.find(padding.output_section_id) ==
            SelectedOutputSectionIDs.end()) {
      continue;
    }
    visiblePaddingCount++;
    const uint64_t paddingSize = padding.end_offset >= padding.start_offset
                                     ? padding.end_offset - padding.start_offset
                                     : 0;
    totalPaddingBytes += paddingSize;
    paddingSizes.push_back(paddingSize);
  }

  const auto sizeUnit = Util::getSizeUnit(paddingSizes);
  QStringList headers;
  headers << "Output Section"
          << "Start Offset"
          << "End Offset" << Util::getSizeHeader("Padding Size", sizeUnit)
          << "Fill Value"
          << "Alignment";
  Table->setColumnCount(headers.size());
  Table->setHorizontalHeaderLabels(headers);

  Table->setRowCount(static_cast<int>(visiblePaddingCount));

  int row = 0;
  for (const auto &padding : paddings) {
    if (!SelectedOutputSectionIDs.empty() &&
        SelectedOutputSectionIDs.find(padding.output_section_id) ==
            SelectedOutputSectionIDs.end()) {
      continue;
    }

    uint64_t paddingSize = 0;
    if (padding.end_offset >= padding.start_offset)
      paddingSize = padding.end_offset - padding.start_offset;

    auto *nameItem = new MapTableWidgetItem(
        getOutputSectionDisplayName(padding.output_section_id));
    nameItem->setToolTip(nameItem->text());
    Table->setItem(row, 0, nameItem);

    auto *startItem = new NumericTableWidgetItem(padding.start_offset, true);
    Table->setItem(row, 1, startItem);

    auto *endItem = new NumericTableWidgetItem(padding.end_offset, true);
    Table->setItem(row, 2, endItem);

    auto *paddingSizeItem = new NumericTableWidgetItem(paddingSize, false);
    paddingSizeItem->setText(Util::formatSize(paddingSize, sizeUnit, Options));
    paddingSizeItem->setToolTip(Util::formatExactBytes(paddingSize, Options));
    Table->setItem(row, 3, paddingSizeItem);

    auto *fillValueItem = new NumericTableWidgetItem(padding.fill_value, true);
    Table->setItem(row, 4, fillValueItem);

    Table->setItem(row, 5,
                   new MapTableWidgetItem(padding.is_alignment ? "Yes" : "No"));
    row++;
  }

  Table->setSortingEnabled(true);

  if (SummaryLabel) {
    SummaryLabel->setText(
        QString::fromStdString("Records: ") +
        QString::number(visiblePaddingCount) +
        QString::fromStdString(" | Total Padding: ") +
        Util::formatSize(totalPaddingBytes, sizeUnit, Options) +
        QStringLiteral(" ") + Util::getSizeUnitName(sizeUnit));
    SummaryLabel->setToolTip(
        Util::formatExactBytes(totalPaddingBytes, Options));
  }
}

#include <dm/Widgets/moc_PaddingTableView.cpp>
