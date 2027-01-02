//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QHeaderView>
#include <dm/Config/MapConfig.h>
#include <dm/Config/MapOptions.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Support/Timer.h>
#include <dm/Support/Util.h>
#include <dm/Support/elf.h>
#include <dm/Widgets/File.h>
#include <dm/Widgets/MapTableWidgetLocaleItem.h>
#include <dm/Widgets/MapTableWidgetRadixItem.h>
#include <dm/Widgets/OutputSectionTableView.h>

using namespace DMFX;

namespace {
std::string getSegmentNamesForOutputSection(const DMFX::MapData *mapData,
                                            const OutputSection &section) {
  if (!mapData)
    return {};

  std::string segmentNames;
  for (auto segmentID : section.segment_id) {
    std::string segmentName = mapData->getSegmentNameFromID(segmentID);
    if (segmentName.empty())
      segmentName = "Segment " + std::to_string(segmentID + 1);
    if (!segmentNames.empty())
      segmentNames += ",";
    segmentNames += segmentName;
  }
  return segmentNames;
}
} // namespace

OutputSectionTableView::OutputSectionTableView(
    QWidget *parent, const MapConfig *config, DMFX::DMFXInfo *DInfo,
    MapOptions *options, const DMFX::MapData *mapData, int rows, int columns,
    bool isInputAnalysisView)
    : SearchableTableView(parent, rows, columns), options(options),
      DMFXInfo(DInfo), Config(config), MapData(mapData),
      IsInputAnalysisView(isInputAnalysisView) {
  tableData = std::make_unique<OutputSectionTableData>(config, DInfo, mapData);
  tableData->prepareOutputSectionData();
  outputSectionTableView = this;
  tableControl = std::make_unique<OutputSectionTableControl>();
}

OutputSectionTableView::~OutputSectionTableView() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying OutputSectionTableView\n";
#endif
}

bool OutputSectionTableView::doSearch(
    std::vector<SearchableTableView::SearchDesc> &list) {
  return true;
}

void OutputSectionTableView::prepareIDsForPaddingTableView() {
  std::unordered_set<MapDataTypes::PaddingIDType> appendIDs;
  for (auto id : ExcludeTableDataIDs) {
    for (auto paddingID : tableData->getPaddingIDsForOutputSectionID(id)) {
      appendIDs.insert(paddingID);
    }
  }
  for (uint64_t id : DMFXInfo->getExcludeList()) {
    for (auto paddingID : tableData->getPaddingIDsForOutputSectionID(id)) {
      appendIDs.insert(paddingID);
    }
  }
  // Send signal to input section view to update its exclude list
  emit updatePaddingTableView(appendIDs);
}

void OutputSectionTableView::displaySearchResults() {}

void OutputSectionTableView::addRadixItem(int x, int y, const uint64_t item,
                                          const uint64_t id,
                                          uint64_t tableDataID) {
  tabItem = new MapTableWidgetRadixItem(options, item, x, y, tableDataID);
  setItem(x, y, tabItem);
}

void OutputSectionTableView::addSizeItem(int x, int y, const uint64_t size,
                                         const uint64_t item, const uint64_t id,
                                         uint64_t tableDataID) {
  // Show size only from selected files for input analysis view.
  // Show size of all input sections coming from selected inputs.
  qulonglong val;
  if (IsInputAnalysisView)
    val = size;
  else
    val = item;
  // Use comma separated values.
  tabItem = new MapTableWidgetLocaleItem(options, val, x, y, tableDataID);
  tabItem->setText(Util::formatSize(val, SizeUnit, options));
  if (val == item) {
    tabItem->setToolTip(Util::formatExactBytes(val, options));
  } else {
    tabItem->setToolTip(
        QStringLiteral("Displayed: ") + Util::formatExactBytes(val, options) +
        QStringLiteral("\nTotal: ") + Util::formatExactBytes(item, options));
  }
  setItem(x, y, tabItem);
}

void OutputSectionTableView::addIntItem(int x, int y, const uint64_t item,
                                        const uint64_t id,
                                        uint64_t tableDataID) {
  tabItem = new MapTableWidgetItem("", tableDataID);
  qulonglong val = item;
  tabItem->setData(Qt::EditRole, val);
  setItem(x, y, tabItem);
}

void OutputSectionTableView::addItem(int x, int y, const std::string item,
                                     const uint64_t id, uint64_t tableDataID) {
  tabItem = new MapTableWidgetItem(QString::fromStdString(item), tableDataID);
  tabItem->setToolTip(QString::fromStdString(item));
  setItem(x, y, tabItem);
}

void OutputSectionTableView::handleCREFPair() {
  // If more than 2 sections are selected, clear selection.
  if (selectedItems().size() > 2) {
    clearSelection();
    return;
  }
  auto items = selectedItems();
  // If 1 section is selected, show all trampolines from that sections and clear
  // rules.
  if (selectedItems().size() == 1) {
    MapTableWidgetItem *item = dynamic_cast<MapTableWidgetItem *>(items.at(0));
    if (!item)
      return;
    tableControl->emitClearRules();
    tableControl->emitShowTrampoline(item->getTableDataID());
    return;
  }
  // If 2 sections are selected, show rules for base and referencing sections.
  // Also clear trampolines shown from last selected output section.
  if (selectedItems().size() == 2) {
    tableControl->emitClearTrampoline();
    MapTableWidgetItem *baseItem =
        dynamic_cast<MapTableWidgetItem *>(items.at(0));
    MapTableWidgetItem *referencingItem =
        dynamic_cast<MapTableWidgetItem *>(items.at(1));
    if (!baseItem || !referencingItem)
      return;
    tableControl->emitShowRulesFromBase(baseItem->getTableDataID());
    tableControl->emitShowRulesFromReferencing(
        referencingItem->getTableDataID());
    return;
  }
}

void OutputSectionTableView::handleOutputSectionCellClick(const int x,
                                                          const int y) {
  // Get QTableWidgetItem * from the OutputSectionTableView.
  // Use the cell coordinates from cellclicked(x,y) signal and cast to
  // MapTableWidgetItem *.
  QTableWidgetItem *i = item(x, y);
  // Check for check-able flag before opening output section details window
  if (getIsBeingEdited())
    return;
  MapTableWidgetItem *item = dynamic_cast<MapTableWidgetItem *>(i);
  if (!item)
    return;

  if (IsCREF)
    handleCREFPair();

  // Skip click on spanned row.
  if (item->text().endsWith("by user"))
    return;
  // Send output section ID from MapTableWidgetItem.
  tableControl->emitShowOutputSectionDetails(item->getTableDataID());

  // Propagate the clicked input section to help drill down analysis
  std::vector<const DMFX::InputSection *> &inputSecs =
      tableData->getInputSectionsForOutputSectionID(item->getTableDataID());
  tableControl->emitInputSectionsForBackFlow(inputSecs);
}

void OutputSectionTableView::prepareIDsForInputSectionView() {
  std::unordered_set<uint64_t> appendIDs;
  for (auto id : ExcludeTableDataIDs) {
    for (auto inSecID : tableData->getInputSectionIDsForOutputSectionID(id)) {
      appendIDs.insert(inSecID);
    }
  }
  for (uint64_t id : DMFXInfo->getExcludeList()) {
    for (uint64_t inSecID :
         tableData->getInputSectionIDsForOutputSectionID(id)) {
      appendIDs.insert(inSecID);
    }
  }
  // Send signal to input section view to update its exclude list
  emit updateInputSectionView(appendIDs);
}

void OutputSectionTableView::highlightOutputSectionsForLinkerScriptIDs(
    const std::unordered_set<MapDataTypes::ScriptFileIDType> &scriptFileIDs) {
  std::unordered_set<MapDataTypes::OutputSectionIDType> outputSectionIDs;
  HighlightedCells.clear();
  QBrush brush = item(0, 1)->background();
  QBrush highLightBrush(QColor(0, 0, 100));
  for (MapDataTypes::ScriptFileIDType scriptID : scriptFileIDs)
    for (MapDataTypes::OutputSectionIDType outputID :
         tableData->getOutputSectionIDsForScriptFileID(scriptID))
      outputSectionIDs.insert(outputID);
  for (int idx = 0; idx < rowCount(); idx++) {
    MapTableWidgetItem *item =
        dynamic_cast<MapTableWidgetItem *>(QTableWidget::item(idx, 0));
    if (outputSectionIDs.find(item->getTableDataID()) !=
        outputSectionIDs.end()) {
      item->setBackground(highLightBrush);
      HighlightedCells.insert(item);
    } else
      item->setBackground(brush);
  }
}

void OutputSectionTableView::clearHighlight() {
  if (HighlightedCells.empty())
    return;
  QBrush brush = item(0, 1)->background();
  for (auto cell : HighlightedCells)
    cell->setBackground(brush);
}

void OutputSectionTableView::prepareIDsForRulesUsedTableView() {
  std::unordered_set<uint64_t> appendIDs;
  for (uint64_t id : ExcludeTableDataIDs) {
    for (uint32_t outSecID : tableData->getRulesForOutputSectionID(id)) {
      appendIDs.insert(outSecID);
    }
  }
  for (auto id : DMFXInfo->getExcludeList()) {
    for (auto outSecID : tableData->getRulesForOutputSectionID(id)) {
      appendIDs.insert(outSecID);
    }
  }
  // Send signal to rules table view to update its exclude list
  emit updateRulesUsedTableView(appendIDs);
}

bool OutputSectionTableView::filterItems(
    const DMFX::MapData::FilterDesc &filter) {
  // reset old filter.
  resetFilterItems();
  if (filter.name.empty())
    return false;
  bool match = false;
  const QString pattern = QString::fromStdString(filter.name);
  Util::SearchMatchMode mode = Util::SearchMatchMode::Substring;
  Qt::CaseSensitivity caseSensitivity = Qt::CaseSensitive;
  if (filter.strategy & DMFX::MapData::FilterStrategy::Wildcard)
    mode = Util::SearchMatchMode::Wildcard;

  // Prepare once, but retain name-column-only matching for output sections.
  const Util::PatternMatcher matcher(pattern, mode, caseSensitivity);
  for (int row = 0; row < rowCount(); ++row) {
    const bool rowMatches = matcher.matchesRow(this, row, 0, 0);
    setRowHidden(row, !rowMatches);
    match = match || rowMatches;
  }
  return match;
}

void OutputSectionTableView::resetFilterItems() {
  for (int i = 0; i < rowCount(); ++i)
    showRow(i);
}

void OutputSectionTableView::StartOutputSectionTableViewTimer(
    DMFXContext &DContext) {
  if (Config->showTimingStats()) {
    OutputSectionTimer =
        new DMTimer(DContext, "Output Sections Table", "Prepare View");
    OutputSectionTimer->start();
    DMFXInfo->recordTimer(
        OutputSectionTimer,
        /*Initial base timer used as Parent*/ DMFXInfo->getDMFXBaseTimer());
  }
}

void OutputSectionTableView::StopOutputSectionTableViewTimer() {
  if (Config->showTimingStats()) {
    if (OutputSectionTimer)
      OutputSectionTimer->stop();
  }
}

void OutputSectionTableView::processSelectedItems() {
  QList<QTableWidgetItem *> selectedItemList = selectedItems();
  if (!selectedItemList.size()) {
    emit setClearSelectionVisibility(false);
    return;
  }
  emit setClearSelectionVisibility(true);
  std::unordered_set<MapDataTypes::OutputSectionIDType>
      outputSectionTableDataIDs;
  for (QTableWidgetItem *item : selectedItemList) {
    MapTableWidgetItem *mapItem = dynamic_cast<MapTableWidgetItem *>(item);
    if (mapItem && mapItem->getTableDataID())
      outputSectionTableDataIDs.insert(mapItem->getTableDataID());
  }
  if (outputSectionTableDataIDs.size())
    emit getSelectedOutputSectionTableIDs(outputSectionTableDataIDs);
}

void OutputSectionTableView::showSectionsFromSizeSummary(
    std::vector<const DMFX::InputSection *> &sections) {
  tableData->prepareOutputSectionData(sections);
  prepareView(DMFXContext::defaultContext());
}

bool OutputSectionTableView::showOutputSectionsByType(
    const std::string &sectionTypeName) {
  if (sectionTypeName.empty() || !MapData)
    return false;

  tableData->prepareOutputSectionData();
  prepareView(DMFXContext::defaultContext());

  bool hasMatch = false;
  for (int row = 0; row < rowCount(); ++row) {
    MapTableWidgetItem *rowItem =
        dynamic_cast<MapTableWidgetItem *>(item(row, 0));
    if (!rowItem) {
      hideRow(row);
      continue;
    }
    if (rowItem->text().contains("have been removed by user")) {
      hideRow(row);
      continue;
    }

    const auto *outputSection =
        MapData->getOutputSectionFromID(rowItem->getTableDataID());
    if (!outputSection) {
      hideRow(row);
      continue;
    }

    const std::string rowType =
        MapData->getSectionTypeString(MapData->getSectionType(*outputSection));
    const bool rowMatches = rowType == sectionTypeName;
    setRowHidden(row, !rowMatches);
    hasMatch = hasMatch || rowMatches;
  }

  return hasMatch;
}

bool OutputSectionTableView::showOutputSectionsForSegment(
    MapDataTypes::SegmentIDType segmentID) {
  if (!MapData)
    return false;

  const auto *segment = MapData->getSegmentFromID(segmentID);
  if (!segment)
    return false;

  tableData->prepareOutputSectionData();
  prepareView(DMFXContext::defaultContext());

  std::unordered_set<MapDataTypes::OutputSectionIDType> outputSectionIDs;
  outputSectionIDs.reserve(segment->output_section_id.size());
  for (uint32_t outputSectionID : segment->output_section_id)
    outputSectionIDs.insert(
        static_cast<MapDataTypes::OutputSectionIDType>(outputSectionID));

  bool hasMatch = false;
  for (int row = 0; row < rowCount(); ++row) {
    MapTableWidgetItem *rowItem =
        dynamic_cast<MapTableWidgetItem *>(item(row, 0));
    if (!rowItem) {
      hideRow(row);
      continue;
    }
    if (rowItem->text().contains("have been removed by user")) {
      hideRow(row);
      continue;
    }

    const bool rowMatches = outputSectionIDs.find(rowItem->getTableDataID()) !=
                            outputSectionIDs.end();
    setRowHidden(row, !rowMatches);
    hasMatch = hasMatch || rowMatches;
  }

  return hasMatch;
}

void OutputSectionTableView::refreshData() {
  // Clear spans for removed output sections
  clearSpans();
  clearContents();
  prepareView(*Context);
}

bool OutputSectionTableView::prepareCREFView(DMFXContext &DContext) {
  // Disable sort before data entry.
  setSortingEnabled(false);
  // Cache context for refresh.
  outputSectionTableDataIDs.clear();
  Context = &DContext;
  // Start Timer.
  StartOutputSectionTableViewTimer(DContext);
  // Clear spans for removed output sections
  clearSpans();
  outputSectionVector = tableData->getOutputSections();
  outputSectionTableDataIDs = tableData->getOutputSectionTableDataIDs();
  // initialize row count with total section count.
  setRowCount(outputSectionVector.size());
  setColumnCount(4);
  std::vector<uint64_t> sizeValues;
  for (size_t row = 0; row < outputSectionVector.size(); ++row) {
    const auto *section = outputSectionVector[row];
    if (!section || !section->output_section_size)
      continue;
    if (ExcludeTableDataIDs.count(outputSectionTableDataIDs[row]) ||
        DMFXInfo->getExcludeList().count(outputSectionTableDataIDs[row]))
      continue;
    uint64_t displayedSize = section->output_section_size;
    if (IsInputAnalysisView && tableData->getSizeMap().count(section))
      displayedSize = tableData->getSizeMap().at(section);
    sizeValues.push_back(displayedSize);
  }
  SizeUnit = Util::getSizeUnit(sizeValues);
  QStringList tabHeader;
  QString tabName = " Output Section";
  tabHeader << tabName << Util::getSizeHeader("Size", SizeUnit)
            << QString::fromStdString("Flags")
            << QString::fromStdString("Segments");
  int counter = 0;
  uint64_t index = 0;
  uint64_t removedItemCount = 0;
  for (auto &i : outputSectionVector) {
    // Exclude adding of data items that are in exclude list
    // skip 0 size sections
    if (!i->output_section_size) {
      index++;
      continue;
    }
    if ((ExcludeTableDataIDs.find(outputSectionTableDataIDs[index]) !=
         ExcludeTableDataIDs.end()) ||
        (DMFXInfo->getExcludeList().find(outputSectionTableDataIDs[index]) !=
         DMFXInfo->getExcludeList().end())) {
      index++;
      removedItemCount++;
      continue;
    }
    uint64_t section_elf_id = i->output_elf_section_id;
    // name
    addItem(counter, 0, tableData->getFromIndex(i->output_section_name_id),
            section_elf_id, outputSectionTableDataIDs[index]);

    // size
    uint64_t sizeFromInput = 0;
    if (tableData->getSizeMap().count(i))
      sizeFromInput = tableData->getSizeMap().at(i);
    addSizeItem(counter, 1, sizeFromInput, i->output_section_size,
                section_elf_id, outputSectionTableDataIDs[index]);

    // flag
    addItem(counter, 2, tableData->getFlagString(i->output_section_permissions),
            section_elf_id, outputSectionTableDataIDs[index]);

    addItem(counter, 3, getSegmentNamesForOutputSection(MapData, *i),
            section_elf_id, outputSectionTableDataIDs[index]);

    index++;
    counter++;
  }
  // update row count with actually rendered sections.
  setRowCount(counter);
  if (removedItemCount) {
    setRowCount(counter + 1);
    tabItem = new MapTableWidgetItem(
        QString::number(removedItemCount) +
        QString::fromStdString(" Output Sections have been removed by user"));
    setItem(counter, 0, tabItem);
    setSpan(counter, 0, 1, columnCount());
  }
  connect(this, &OutputSectionTableView::cellClicked, this,
          &OutputSectionTableView::handleOutputSectionCellClick,
          Qt::UniqueConnection);
  // Resize for large sections names.
  resizeColumnToContents(0);
  // Object Name for StyleSheet control.
  setObjectName("OutputSectionTableView");
  // Form Columns.
  setHorizontalHeaderLabels(tabHeader);
  // Tooltip hint name set to title.
  setToolTip(tabName);
  // Disable Cell Edits.
  setEditTriggers(QAbstractItemView::NoEditTriggers);
  // Number/String sort.
  // Caution: No data items should be added after setSortingEnabled() for sort
  // to work.
  setSortingEnabled(true);
  configure();
  // Stop Timer.
  StopOutputSectionTableViewTimer();
  return true;
}

bool OutputSectionTableView::prepareView(DMFXContext &DContext) {
  // Disable sort before data entry.
  setSortingEnabled(false);
  // Cache context for refresh.
  Context = &DContext;
  // Start Timer.
  StartOutputSectionTableViewTimer(DContext);
  // Clear spans for removed output sections
  clearSpans();
  // Old table items are about to be replaced/removed; drop cached pointers
  // and accumulated sizes to avoid dangling references and stale growth.
  HighlightedCells.clear();
  renderedSectionSizes.clear();
  outputSectionVector = tableData->getOutputSections();
  outputSectionTableDataIDs = tableData->getOutputSectionTableDataIDs();
  // initialize row count with total section count.
  setRowCount(outputSectionVector.size());
  setColumnCount(11);
  std::vector<uint64_t> sizeValues;
  for (size_t row = 0; row < outputSectionVector.size(); ++row) {
    const auto *section = outputSectionVector[row];
    if (!section || !section->output_section_size)
      continue;
    if (ExcludeTableDataIDs.count(outputSectionTableDataIDs[row]) ||
        DMFXInfo->getExcludeList().count(outputSectionTableDataIDs[row]))
      continue;
    uint64_t displayedSize = section->output_section_size;
    if (IsInputAnalysisView && tableData->getSizeMap().count(section))
      displayedSize = tableData->getSizeMap().at(section);
    sizeValues.push_back(displayedSize);
    sizeValues.push_back(tableData->getPaddingSizeForOutputSectionID(
        outputSectionTableDataIDs[row]));
    sizeValues.push_back(section->entry_size);
  }
  SizeUnit = Util::getSizeUnit(sizeValues);
  QStringList tabHeader;
  QString tabName = " Output Section";
  tabHeader << tabName << Util::getSizeHeader("Size", SizeUnit)
            << Util::getSizeHeader("Padding", SizeUnit)
            << QString::fromStdString("ELF Type")
            << QString::fromStdString("Offset") << QString::fromStdString("VMA")
            << QString::fromStdString("LMA")
            << QString::fromStdString("Alignment")
            << Util::getSizeHeader("Entry Size", SizeUnit)
            << QString::fromStdString("Flags")
            << QString::fromStdString("Segments");
  int counter = 0;
  uint64_t index = 0;
  uint64_t removedItemCount = 0;
  for (auto &i : outputSectionVector) {
    // Exclude adding of data items that are in exclude list
    // skip 0 size sections
    if (!i->output_section_size) {
      index++;
      continue;
    }
    if ((ExcludeTableDataIDs.find(outputSectionTableDataIDs[index]) !=
         ExcludeTableDataIDs.end()) ||
        (DMFXInfo->getExcludeList().find(outputSectionTableDataIDs[index]) !=
         DMFXInfo->getExcludeList().end())) {
      index++;
      removedItemCount++;
      continue;
    }
    uint64_t section_elf_id = i->output_elf_section_id;
    // name
    addItem(counter, 0, tableData->getFromIndex(i->output_section_name_id),
            section_elf_id, outputSectionTableDataIDs[index]);

    // size
    uint64_t sizeFromInput = 0;
    if (tableData->getSizeMap().count(i))
      sizeFromInput = tableData->getSizeMap().at(i);
    addSizeItem(counter, 1, sizeFromInput, i->output_section_size,
                section_elf_id, outputSectionTableDataIDs[index]);
    renderedSectionSizes.push_back(i->output_section_size);

    // Padding size.
    uint64_t paddingSize = tableData->getPaddingSizeForOutputSectionID(
        outputSectionTableDataIDs[index]);
    addSizeItem(counter, 2, paddingSize, paddingSize, section_elf_id,
                outputSectionTableDataIDs[index]);

    // ELF Type (strip the "SHT_" prefix when present; metadata type names
    // from a binary map are not guaranteed to carry it or be >= 4 chars).
    std::string type = tableData->getELFTypeString(i->output_section_type);
    if (type.rfind("SHT_", 0) == 0)
      type = type.substr(4);
    addItem(counter, 3, type, section_elf_id, outputSectionTableDataIDs[index]);

    // offset
    addRadixItem(counter, 4, i->output_section_offset, section_elf_id,
                 outputSectionTableDataIDs[index]);

    // vma
    if ((i->output_section_permissions & SHF_ALLOC) == 0)
      addRadixItem(counter, 5, 0, section_elf_id,
                   outputSectionTableDataIDs[index]);
    else
      addRadixItem(counter, 5, i->virtual_address, section_elf_id,
                   outputSectionTableDataIDs[index]);

    // lma
    addRadixItem(counter, 6, i->physical_address, section_elf_id,
                 outputSectionTableDataIDs[index]);

    // alignment
    addRadixItem(counter, 7, i->output_section_alignment, section_elf_id,
                 outputSectionTableDataIDs[index]);

    // entry size
    addSizeItem(counter, 8, i->entry_size, i->entry_size, section_elf_id,
                outputSectionTableDataIDs[index]);

    // flag
    addItem(counter, 9, tableData->getFlagString(i->output_section_permissions),
            section_elf_id, outputSectionTableDataIDs[index]);

    addItem(counter, 10, getSegmentNamesForOutputSection(MapData, *i),
            section_elf_id, outputSectionTableDataIDs[index]);

    index++;
    counter++;
  }
  // update row count with actually rendered sections.
  setRowCount(counter);
  if (removedItemCount) {
    setRowCount(counter + 1);
    tabItem = new MapTableWidgetItem(
        QString::number(removedItemCount) +
        QString::fromStdString(" Output Sections have been removed by user"));
    setItem(counter, 0, tabItem);
    setSpan(counter, 0, 1, columnCount());
  }
  connect(this, &OutputSectionTableView::cellClicked, this,
          &OutputSectionTableView::handleOutputSectionCellClick,
          Qt::UniqueConnection);
  // Object Name for StyleSheet control.
  setObjectName("OutputSectionTableView");
  // Form Columns.
  setHorizontalHeaderLabels(tabHeader);
  // Allow Big names in cells.
  horizontalHeader()->resizeSections(QHeaderView::Stretch);
  // Tooltip hint name set to title.
  setToolTip(tabName);
  // Enable complete table selection Button.
  setCornerButtonEnabled(true);
  // Disable Cell Edits.
  setEditTriggers(QAbstractItemView::NoEditTriggers);
  // Number/String sort.
  // Caution: No data items should be added after setSortingEnabled() for sort
  // to work.
  setSortingEnabled(true);
  configure();
  // Stop Timer.
  StopOutputSectionTableViewTimer();
  return true;
}

void OutputSectionTableView::configure() {
  // Allow Big names in cells with auto resize based on available space.
  // Removing this will allow width exactly needed by long names.
  horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  // Disable Cell Edits.
  setEditTriggers(QAbstractItemView::NoEditTriggers);
  std::unique_ptr<File> styleFile =
      std::make_unique<File>(":/StyleSheets/tableview_dark.qss", this);
  if (styleFile->open(QFile::ReadOnly))
    setStyleSheet(QString::fromLatin1(styleFile->readAll().trimmed()));
}

std::unordered_map<std::string, uint64_t>
OutputSectionTableView::getOutputSectionViewData() {
  std::unordered_map<std::string, uint64_t> testData;
  std::vector<const DMFX::OutputSection *> data =
      tableData->getOutputSections();
  for (auto &i : data)
    testData.insert({tableData->getFromIndex(i->output_section_name_id),
                     i->output_section_size});
  return testData;
}

std::vector<uint64_t> OutputSectionTableView::getRenderedSectionSizes() const {
  return renderedSectionSizes;
}

bool OutputSectionTableView::verifyView() const {
  if (!outputSectionTableView)
    return false;
  return true;
}

OutputSectionTableView *OutputSectionTableView::getView() const {
  return outputSectionTableView;
}

bool OutputSectionTableView::hasView() const {
  return outputSectionTableView != nullptr;
}

#include <dm/Widgets/moc_OutputSectionTableView.cpp>
