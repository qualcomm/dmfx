//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QFile>
#include <QHeaderView>
#include <QStringList>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapOptions.h>
#include <dm/Support/Util.h>
#include <dm/Widgets/MapTableWidgetItem.h>
#include <dm/Widgets/MapTableWidgetLocaleItem.h>
#include <dm/Widgets/MapTableWidgetRadixItem.h>
#include <dm/Widgets/SegmentsTableView.h>

using namespace DMFX;

namespace {
constexpr int segmentColumn = 0;
constexpr int typeColumn = 1;
constexpr int permissionsColumn = 2;
constexpr int virtualAddressColumn = 3;
constexpr int physicalAddressColumn = 4;
constexpr int offsetColumn = 5;
constexpr int fileSizeColumn = 6;
constexpr int memorySizeColumn = 7;
constexpr int alignmentColumn = 8;
constexpr int outputSectionsColumn = 9;
constexpr int totalColumnCount = 10;
} // namespace

DMFX::SegmentsTableView::SegmentsTableView(
    QWidget *parent, const MapConfig *config, DMFX::DMFXInfo *DInfo,
    MapOptions *options, const DMFX::MapData *mapData, int rows, int columns)
    : SearchableTableView(parent, rows, columns), Options(options) {
  TableData = std::make_unique<SegmentsTableData>(config, DInfo, mapData);
  TableData->prepareSegmentsData();
  if (TableData->hasData()) {
    SegmentsView = this;
    TableControl = std::make_unique<SegmentsTableControl>();
  }
}

DMFX::SegmentsTableView::~SegmentsTableView() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SegmentsTableView\n";
#endif
}

bool DMFX::SegmentsTableView::prepareView(DMFXContext &) {
  setSortingEnabled(false);
  clearSpans();
  clearContents();
  TableData->prepareSegmentsData();

  const auto &rows = TableData->getRows();
  std::vector<uint64_t> sizes;
  sizes.reserve(rows.size() * 2);
  for (const auto &row : rows) {
    sizes.push_back(row.fileSize);
    sizes.push_back(row.memorySize);
  }
  SizeUnit = Util::getSizeUnit(sizes);
  SegmentsView = rows.empty() ? nullptr : this;
  setRowCount(static_cast<int>(rows.size()));
  setColumnCount(totalColumnCount);

  const QStringList headers = {"Segment",
                               "Type",
                               "Permissions",
                               "VMA",
                               "LMA",
                               "Offset",
                               Util::getSizeHeader("File Size", SizeUnit),
                               Util::getSizeHeader("Memory Size", SizeUnit),
                               "Alignment",
                               "Output Sections"};
  const QStringList tips = {"Segment name",
                            "Segment ELF type",
                            "Segment permissions",
                            "Segment virtual address",
                            "Segment physical address",
                            "Segment file offset",
                            "Segment file size",
                            "Segment memory size",
                            "Segment alignment",
                            "Output sections inside segment"};
  setHorizontalHeaderLabelsAndToolTip(headers, tips);

  for (int row = 0; row < static_cast<int>(rows.size()); ++row) {
    const auto &segment = rows[static_cast<size_t>(row)];
    addStringItem(row, segmentColumn, segment.name, segment.id);
    addStringItem(row, typeColumn, segment.type, segment.id);
    addStringItem(row, permissionsColumn, segment.permissions, segment.id);
    addRadixItem(row, virtualAddressColumn, segment.virtualAddress, segment.id);
    addRadixItem(row, physicalAddressColumn, segment.physicalAddress,
                 segment.id);
    addRadixItem(row, offsetColumn, segment.offset, segment.id);
    addSizeItem(row, fileSizeColumn, segment.fileSize, segment.id);
    addSizeItem(row, memorySizeColumn, segment.memorySize, segment.id);
    addRadixItem(row, alignmentColumn, segment.alignment, segment.id);
    addStringItem(row, outputSectionsColumn, segment.outputSections,
                  segment.id);
  }

  connect(this, &DMFX::SegmentsTableView::cellClicked, this,
          &DMFX::SegmentsTableView::handleSegmentCellClick,
          Qt::UniqueConnection);

  setObjectName("SegmentsTableView");
  setToolTip("Segments");
  setCornerButtonEnabled(true);
  setEditTriggers(QAbstractItemView::NoEditTriggers);
  setSelectionBehavior(QAbstractItemView::SelectRows);
  setSortingEnabled(true);
  sortItems(memorySizeColumn, Qt::DescendingOrder);
  configure();
  return hasView();
}

void DMFX::SegmentsTableView::addStringItem(int row, int column,
                                            const std::string &value,
                                            uint64_t tableDataID) {
  auto *tableItem =
      new MapTableWidgetItem(QString::fromStdString(value), tableDataID);
  tableItem->setToolTip(QString::fromStdString(value));
  setItem(row, column, tableItem);
}

void DMFX::SegmentsTableView::addSizeItem(int row, int column, uint64_t value,
                                          uint64_t tableDataID) {
  auto *tableItem =
      new MapTableWidgetLocaleItem(Options, value, row, column, tableDataID);
  tableItem->setText(Util::formatSize(value, SizeUnit, Options));
  tableItem->setToolTip(Util::formatExactBytes(value, Options));
  setItem(row, column, tableItem);
}

void DMFX::SegmentsTableView::addRadixItem(int row, int column, uint64_t value,
                                           uint64_t tableDataID) {
  auto *tableItem =
      new MapTableWidgetRadixItem(Options, value, row, column, tableDataID);
  setItem(row, column, tableItem);
}

bool DMFX::SegmentsTableView::filterItems(
    const DMFX::MapData::FilterDesc &filter) {
  resetFilterItems();
  if (filter.name.empty())
    return false;

  bool match = false;
  const QString pattern = QString::fromStdString(filter.name);
  Util::SearchMatchMode mode = Util::SearchMatchMode::Substring;
  Qt::CaseSensitivity caseSensitivity = Qt::CaseSensitive;
  if (filter.strategy & DMFX::MapData::FilterStrategy::Wildcard)
    mode = Util::SearchMatchMode::Wildcard;

  // Share one expression across this pass, including segment metadata cells.
  const Util::PatternMatcher matcher(pattern, mode, caseSensitivity);
  for (int row = 0; row < rowCount(); ++row) {
    const bool rowMatches = matcher.matchesRow(this, row);
    setRowHidden(row, !rowMatches);
    match = match || rowMatches;
  }
  return match;
}

void DMFX::SegmentsTableView::resetFilterItems() {
  for (int row = 0; row < rowCount(); ++row)
    showRow(row);
}

void DMFX::SegmentsTableView::handleSegmentCellClick(const int row,
                                                     const int column) {
  if (getIsBeingEdited())
    return;

  auto *tableItem = dynamic_cast<MapTableWidgetItem *>(item(row, column));
  if (!tableItem || !TableControl)
    return;

  TableControl->emitShowSegmentDetails(tableItem->getTableDataID());
}

void DMFX::SegmentsTableView::configure() {
  horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  setEditTriggers(QAbstractItemView::NoEditTriggers);
  QFile styleFile(":/StyleSheets/tableview_dark.qss");
  if (styleFile.open(QFile::ReadOnly))
    setStyleSheet(QString::fromLatin1(styleFile.readAll().trimmed()));
}

bool DMFX::SegmentsTableView::refreshView(std::string) {
  return prepareView(DMFXContext::defaultContext());
}

bool DMFX::SegmentsTableView::doSearch(std::vector<SearchDesc> &) {
  return true;
}

void DMFX::SegmentsTableView::displaySearchResults() {}

DMFX::SegmentsTableView *DMFX::SegmentsTableView::getView() const {
  return SegmentsView;
}

bool DMFX::SegmentsTableView::verifyView() const {
  return TableData && TableData->hasData();
}

bool DMFX::SegmentsTableView::hasView() const {
  return SegmentsView != nullptr;
}

#include <dm/Widgets/moc_SegmentsTableView.cpp>
