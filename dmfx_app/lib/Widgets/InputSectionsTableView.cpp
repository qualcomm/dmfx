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
#include <dm/Widgets/InputSectionsTableView.h>
#include <dm/Widgets/MapTableWidgetItem.h>
#include <dm/Widgets/MapTableWidgetLocaleItem.h>
#include <dm/Widgets/MapTableWidgetRadixItem.h>

using namespace DMFX;

namespace {
constexpr size_t uniformRowHeightThreshold = 1000;
constexpr int inputSectionColumn = 0;
constexpr int sizeColumn = 1;
constexpr int virtualAddressColumn = 2;
constexpr int physicalAddressColumn = 3;
constexpr int typeColumn = 4;
constexpr int flagsColumn = 5;
constexpr int outputSectionColumn = 6;
constexpr int inputFileColumn = 7;
constexpr int archiveColumn = 8;
constexpr int totalColumnCount = 9;
} // namespace

DMFX::InputSectionsTableView::InputSectionsTableView(
    QWidget *parent, const MapConfig *config, DMFX::DMFXInfo *DInfo,
    MapOptions *options, const DMFX::MapData *mapData, int rows, int columns)
    : SearchableTableView(parent, rows, columns), Options(options),
      MapData(mapData) {
  TableData = std::make_unique<InputSectionsTableData>(config, DInfo, mapData);
  TableData->prepareInputSectionsData();
  if (TableData->hasData()) {
    InputSectionsView = this;
    TableControl = std::make_unique<InputSectionsTableControl>();
  }
}

DMFX::InputSectionsTableView::~InputSectionsTableView() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying InputSectionsTableView\n";
#endif
}

bool DMFX::InputSectionsTableView::prepareView(DMFXContext &) {
  setSortingEnabled(false);
  clearSpans();
  clearContents();
  TableData->prepareInputSectionsData();

  const auto &rows = TableData->getRows();
  std::vector<uint64_t> sizes;
  sizes.reserve(rows.size());
  for (const auto &row : rows)
    sizes.push_back(row.size);
  SizeUnit = Util::getSizeUnit(sizes);
  InputSectionsView = rows.empty() ? nullptr : this;
  setUniformRowHeights(rows.size() > uniformRowHeightThreshold);
  setRowCount(static_cast<int>(rows.size()));
  setColumnCount(totalColumnCount);

  const QStringList headers = {"Input Section",
                               Util::getSizeHeader("Size", SizeUnit),
                               "VMA",
                               "LMA",
                               "Type",
                               "Flags",
                               "Output Section",
                               "Origin Input Object File",
                               "Origin Archive File"};
  const QStringList tips = {"Input section name",
                            "Input section size in bytes",
                            "Input section virtual address",
                            "Input section physical address",
                            "Input section ELF type",
                            "Input section ELF flags",
                            "Owning output section",
                            "Origin input object file",
                            "Origin archive file"};
  setHorizontalHeaderLabelsAndToolTip(headers, tips);

  for (int row = 0; row < static_cast<int>(rows.size()); ++row) {
    const auto &inputSection = rows[static_cast<size_t>(row)];
    addStringItem(row, inputSectionColumn, inputSection.inputSection,
                  inputSection.id);
    addSizeItem(row, sizeColumn, inputSection.size, inputSection.id);
    addRadixItem(row, virtualAddressColumn, inputSection.virtualAddress,
                 inputSection.id);
    addRadixItem(row, physicalAddressColumn, inputSection.physicalAddress,
                 inputSection.id);
    addStringItem(row, typeColumn, inputSection.type, inputSection.id);
    addStringItem(row, flagsColumn, inputSection.flags, inputSection.id);
    addStringItem(row, outputSectionColumn, inputSection.outputSection,
                  inputSection.id);
    addStringItem(row, inputFileColumn, inputSection.inputFile,
                  inputSection.id);
    addStringItem(row, archiveColumn, inputSection.archive, inputSection.id);
  }

  connect(this, &DMFX::InputSectionsTableView::cellClicked, this,
          &DMFX::InputSectionsTableView::handleInputSectionCellClick,
          Qt::UniqueConnection);

  setObjectName("InputSectionsTableView");
  setToolTip("Input Sections");
  setCornerButtonEnabled(true);
  setEditTriggers(QAbstractItemView::NoEditTriggers);
  setSelectionBehavior(QAbstractItemView::SelectRows);
  // setSortingEnabled(true) already sorts descending by the size column
  // (MapTableView::sortBySizeColumn); sorting again here is redundant.
  setSortingEnabled(true);
  configure();
  return hasView();
}

void DMFX::InputSectionsTableView::addStringItem(int row, int column,
                                                 const std::string &value,
                                                 uint64_t tableDataID) {
  auto *tableItem =
      new MapTableWidgetItem(QString::fromStdString(value), tableDataID);
  tableItem->setToolTip(QString::fromStdString(value));
  setItem(row, column, tableItem);
}

void DMFX::InputSectionsTableView::addSizeItem(int row, int column,
                                               uint64_t value,
                                               uint64_t tableDataID) {
  auto *tableItem =
      new MapTableWidgetLocaleItem(Options, value, row, column, tableDataID);
  tableItem->setText(Util::formatSize(value, SizeUnit, Options));
  tableItem->setToolTip(Util::formatExactBytes(value, Options));
  setItem(row, column, tableItem);
}

void DMFX::InputSectionsTableView::addRadixItem(int row, int column,
                                                uint64_t value,
                                                uint64_t tableDataID) {
  auto *tableItem =
      new MapTableWidgetRadixItem(Options, value, row, column, tableDataID);
  setItem(row, column, tableItem);
}

bool DMFX::InputSectionsTableView::filterItems(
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

  // Prepare outside the row loop; matchesRow retains metadata-cell matching.
  const Util::PatternMatcher matcher(pattern, mode, caseSensitivity);
  for (int row = 0; row < rowCount(); ++row) {
    const bool rowMatches = matcher.matchesRow(this, row);
    setRowHidden(row, !rowMatches);
    match = match || rowMatches;
  }
  return match;
}

void DMFX::InputSectionsTableView::resetFilterItems() {
  for (int row = 0; row < rowCount(); ++row)
    showRow(row);
}

bool DMFX::InputSectionsTableView::showInputSectionsByType(
    const std::string &sectionTypeName) {
  if (!MapData)
    return false;

  bool matched = false;
  for (int row = 0; row < rowCount(); ++row) {
    auto *tableItem =
        dynamic_cast<MapTableWidgetItem *>(item(row, inputSectionColumn));
    if (!tableItem)
      continue;

    const auto *inputSection = MapData->getInputSectionFromID(
        static_cast<MapDataTypes::InputSectionIDType>(
            tableItem->getTableDataID()));
    const bool rowMatches =
        inputSection &&
        MapData->getSectionTypeString(MapData->getSectionType(*inputSection)) ==
            sectionTypeName;
    setRowHidden(row, !rowMatches);
    matched = matched || rowMatches;
  }
  return matched;
}

void DMFX::InputSectionsTableView::handleInputSectionCellClick(
    const int row, const int column) {
  if (getIsBeingEdited())
    return;

  auto *tableItem = dynamic_cast<MapTableWidgetItem *>(item(row, column));
  if (!tableItem)
    tableItem =
        dynamic_cast<MapTableWidgetItem *>(item(row, inputSectionColumn));
  if (!tableItem || !TableControl)
    return;

  TableControl->emitShowInputSectionDetails(tableItem->getTableDataID());
}

void DMFX::InputSectionsTableView::configure() {
  horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  setEditTriggers(QAbstractItemView::NoEditTriggers);
  QFile styleFile(":/StyleSheets/tableview_dark.qss");
  if (styleFile.open(QFile::ReadOnly))
    setStyleSheet(QString::fromLatin1(styleFile.readAll().trimmed()));
}

bool DMFX::InputSectionsTableView::refreshView(std::string) {
  return prepareView(DMFXContext::defaultContext());
}

bool DMFX::InputSectionsTableView::doSearch(std::vector<SearchDesc> &) {
  return true;
}

void DMFX::InputSectionsTableView::displaySearchResults() {}

DMFX::InputSectionsTableView *DMFX::InputSectionsTableView::getView() const {
  return InputSectionsView;
}

bool DMFX::InputSectionsTableView::verifyView() const {
  return TableData && TableData->hasData();
}

bool DMFX::InputSectionsTableView::hasView() const {
  return InputSectionsView != nullptr;
}

#include <dm/Widgets/moc_InputSectionsTableView.cpp>
