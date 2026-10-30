#include <QFile>
#include <QHeaderView>
#include <QStringList>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapOptions.h>
#include <dm/Support/Util.h>
#include <dm/Widgets/MapTableWidgetItem.h>
#include <dm/Widgets/MapTableWidgetLocaleItem.h>
#include <dm/Widgets/MapTableWidgetRadixItem.h>
#include <dm/Widgets/SymbolsTableView.h>

using namespace DMFX;

namespace {
constexpr size_t uniformRowHeightThreshold = 2000;
constexpr int symbolColumn = 0;
constexpr int sizeColumn = 1;
constexpr int valueColumn = 2;
constexpr int typeColumn = 3;
constexpr int bindingColumn = 4;
constexpr int outputSectionColumn = 5;
constexpr int inputSectionColumn = 6;
constexpr int inputFileColumn = 7;
constexpr int archiveColumn = 8;
constexpr int totalColumnCount = 9;
constexpr int outputSectionIDRole = Qt::UserRole + 1;
constexpr int inputSectionIDRole = Qt::UserRole + 2;
} // namespace

DMFX::SymbolsTableView::SymbolsTableView(
    QWidget *parent, const MapConfig *config, DMFX::DMFXInfo *DInfo,
    MapOptions *options, const DMFX::MapData *mapData, int rows, int columns)
    : SearchableTableView(parent, rows, columns), Options(options) {
  (void)config;
  (void)DInfo;
  TableData = std::make_unique<SymbolsTableData>(config, DInfo, mapData);
  TableData->prepareSymbolsData();
  if (TableData->hasData()) {
    SymbolsView = this;
    TableControl = std::make_unique<SymbolsTableControl>();
  }
}

DMFX::SymbolsTableView::~SymbolsTableView() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SymbolsTableView\n";
#endif
}

bool DMFX::SymbolsTableView::prepareView(DMFXContext &) {
  setSortingEnabled(false);
  clearSpans();
  clearContents();
  TableData->prepareSymbolsData();

  const auto &rows = TableData->getRows();
  std::vector<uint64_t> sizes;
  sizes.reserve(rows.size());
  for (const auto &row : rows)
    sizes.push_back(row.size);
  SizeUnit = Util::getSizeUnit(sizes);
  SymbolsView = rows.empty() ? nullptr : this;
  setUniformRowHeights(rows.size() > uniformRowHeightThreshold);
  setRowCount(static_cast<int>(rows.size()));
  setColumnCount(totalColumnCount);

  const QStringList headers = {
      "Symbol",        Util::getSizeHeader("Size", SizeUnit),
      "Value",         "Type",
      "Binding",       "Output Section",
      "Input Section", "Input File",
      "Archive"};
  const QStringList tips = {"Symbol name",
                            "Symbol size in bytes",
                            "Symbol address or value",
                            "Symbol type",
                            "ELF binding, when available",
                            "Owning output section",
                            "Owning input section, when available",
                            "Owning input file, when available",
                            "Owning archive, when available"};
  setHorizontalHeaderLabelsAndToolTip(headers, tips);

  for (int row = 0; row < static_cast<int>(rows.size()); ++row) {
    const auto &symbol = rows[static_cast<size_t>(row)];
    addStringItem(row, symbolColumn, symbol.name, symbol.id);
    addSizeItem(row, sizeColumn, symbol.size, symbol.id);
    addRadixItem(row, valueColumn, symbol.value, symbol.id);
    addStringItem(row, typeColumn, symbol.type, symbol.id);
    addStringItem(row, bindingColumn, symbol.binding, symbol.id);
    addStringItem(row, outputSectionColumn, symbol.outputSection, symbol.id);
    addStringItem(row, inputSectionColumn, symbol.inputSection, symbol.id);
    addStringItem(row, inputFileColumn, symbol.inputFile, symbol.id);
    addStringItem(row, archiveColumn, symbol.archive, symbol.id);
    if (QTableWidgetItem *rowItem = item(row, symbolColumn))
      rowItem->setData(outputSectionIDRole,
                       QVariant::fromValue<qulonglong>(symbol.outputSectionID));
    if (QTableWidgetItem *rowItem = item(row, symbolColumn))
      rowItem->setData(inputSectionIDRole,
                       QVariant::fromValue<qulonglong>(symbol.inputSectionID));
  }

  connect(this, &DMFX::SymbolsTableView::cellClicked, this,
          &DMFX::SymbolsTableView::handleSymbolCellClick, Qt::UniqueConnection);

  setObjectName("SymbolsTableView");
  setToolTip("Symbols");
  setCornerButtonEnabled(true);
  setEditTriggers(QAbstractItemView::NoEditTriggers);
  setSelectionBehavior(QAbstractItemView::SelectRows);
  setSortingEnabled(true);
  sortItems(sizeColumn, Qt::DescendingOrder);
  configure();
  return hasView();
}

void DMFX::SymbolsTableView::addStringItem(int row, int column,
                                           const std::string &value,
                                           uint64_t tableDataID) {
  auto *tableItem =
      new MapTableWidgetItem(QString::fromStdString(value), tableDataID);
  tableItem->setToolTip(QString::fromStdString(value));
  setItem(row, column, tableItem);
}

void DMFX::SymbolsTableView::addSizeItem(int row, int column, uint64_t value,
                                         uint64_t tableDataID) {
  auto *tableItem =
      new MapTableWidgetLocaleItem(Options, value, row, column, tableDataID);
  tableItem->setText(Util::formatSize(value, SizeUnit, Options));
  tableItem->setToolTip(Util::formatExactBytes(value, Options));
  setItem(row, column, tableItem);
}

void DMFX::SymbolsTableView::addRadixItem(int row, int column, uint64_t value,
                                          uint64_t tableDataID) {
  auto *tableItem =
      new MapTableWidgetRadixItem(Options, value, row, column, tableDataID);
  setItem(row, column, tableItem);
}

bool DMFX::SymbolsTableView::filterItems(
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

  for (int row = 0; row < rowCount(); ++row) {
    const bool rowMatches =
        Util::tableRowMatches(this, row, pattern, mode, caseSensitivity);
    setRowHidden(row, !rowMatches);
    match = match || rowMatches;
  }
  return match;
}

void DMFX::SymbolsTableView::resetFilterItems() {
  for (int row = 0; row < rowCount(); ++row)
    showRow(row);
}

void DMFX::SymbolsTableView::handleSymbolCellClick(const int row,
                                                   const int column) {
  if (getIsBeingEdited())
    return;

  auto *tableItem = dynamic_cast<MapTableWidgetItem *>(item(row, column));
  if (!tableItem || !TableControl)
    return;

  TableControl->emitShowSymbolDetails(tableItem->getTableDataID());
}

QString DMFX::SymbolsTableView::dumpSymbolsForTesting() const {
  QStringList lines;
  for (int row = 0; row < rowCount(); ++row) {
    QStringList fields;
    for (int column = 0; column < columnCount(); ++column) {
      const QTableWidgetItem *tableItem = item(row, column);
      fields << (tableItem ? tableItem->text() : QString());
    }
    lines << fields.join(QLatin1Char('|'));
  }
  if (lines.isEmpty())
    return QString();
  return lines.join(QLatin1Char('\n')) + QLatin1Char('\n');
}

bool DMFX::SymbolsTableView::showSymbolsForOutputSection(
    MapDataTypes::OutputSectionIDType outputSectionID) {
  bool hasMatch = false;
  for (int row = 0; row < rowCount(); ++row) {
    QTableWidgetItem *rowItem = item(row, symbolColumn);
    if (!rowItem) {
      setRowHidden(row, true);
      continue;
    }

    const bool rowMatches =
        rowItem->data(outputSectionIDRole).toULongLong() == outputSectionID;
    setRowHidden(row, !rowMatches);
    hasMatch = hasMatch || rowMatches;
  }

  return hasMatch;
}

bool DMFX::SymbolsTableView::showSymbolsForInputSection(
    MapDataTypes::InputSectionIDType inputSectionID) {
  bool hasMatch = false;
  for (int row = 0; row < rowCount(); ++row) {
    QTableWidgetItem *rowItem = item(row, symbolColumn);
    if (!rowItem) {
      setRowHidden(row, true);
      continue;
    }

    const bool rowMatches =
        rowItem->data(inputSectionIDRole).toULongLong() == inputSectionID;
    setRowHidden(row, !rowMatches);
    hasMatch = hasMatch || rowMatches;
  }

  return hasMatch;
}

void DMFX::SymbolsTableView::configure() {
  horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  setEditTriggers(QAbstractItemView::NoEditTriggers);
  QFile styleFile(":/StyleSheets/tableview_dark.qss");
  if (styleFile.open(QFile::ReadOnly))
    setStyleSheet(QString::fromLatin1(styleFile.readAll().trimmed()));
}

bool DMFX::SymbolsTableView::refreshView(std::string) {
  return prepareView(DMFXContext::defaultContext());
}

bool DMFX::SymbolsTableView::doSearch(std::vector<SearchDesc> &) {
  return true;
}

void DMFX::SymbolsTableView::displaySearchResults() {}

DMFX::SymbolsTableView *DMFX::SymbolsTableView::getView() const {
  return SymbolsView;
}

bool DMFX::SymbolsTableView::verifyView() const {
  return TableData && TableData->hasData();
}

bool DMFX::SymbolsTableView::hasView() const { return SymbolsView != nullptr; }

#include <dm/Widgets/moc_SymbolsTableView.cpp>
