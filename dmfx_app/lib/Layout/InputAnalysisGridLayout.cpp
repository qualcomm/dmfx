// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include <QBrush>
#include <QColor>
#include <QGraphicsLayout>
#include <QHeaderView>
#include <QLegend>
#include <QStyleOptionViewItem>
#include <QStyledItemDelegate>
#include <QTableWidgetItem>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QWidget>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <algorithm>
#include <array>
#include <dm/Charts/ChartSupport.h>
#include <dm/Charts/MapPieSeries.h>
#include <dm/Config/DMFXState.h>
#include <dm/Config/MapOptions.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/InputAnalysisGridLayout.h>
#include <dm/Support/Util.h>
#include <dm/Widgets/MapTabWidget.h>
#include <dm/Widgets/MapTableView.h>
#include <limits>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <utility>

using namespace DMFX;

namespace {

QString toQString(const std::string &value) {
  return QString::fromStdString(value);
}

QString formatHex(uint64_t value) {
  return QStringLiteral("0x%1").arg(value, 0, 16);
}

constexpr int sectionTypeRole = Qt::UserRole + 1;
constexpr int inputIDRole = Qt::UserRole + 2;

QString normalizedInputPath(const DMFX::MapData *mapData, uint32_t inputID) {
  const auto *input = mapData->getInputFileFromID(inputID);
  if (!input)
    return QString();

  return Util::normalizedInputPath(
      toQString(mapData->getArchiveName(*input)),
      toQString(mapData->getInputFileName(*input)));
}

QString inputAnalysisDarkStyleSheet() {
  return QStringLiteral(R"(
#InputAnalysisWidget {
    background-color: #232629;
    color: #eff0f1;
}

#InputAnalysisWidget QLabel {
    background-color: #232629;
    color: #eff0f1;
}

#InputAnalysisWidget QLineEdit {
    background-color: #31363b;
    border: 1px solid #76797c;
    border-radius: 4px;
    color: #eff0f1;
    padding: 4px;
    selection-background-color: darkgreen;
    selection-color: #eff0f1;
}

#InputAnalysisWidget QPushButton {
    background-color: #31363b;
    border: 1px solid #76797c;
    border-radius: 4px;
    color: #eff0f1;
    min-height: 24px;
    padding: 2px 12px;
}

#InputAnalysisWidget QPushButton:hover {
    background-color: darkgreen;
}

#InputAnalysisWidget QTabWidget::pane {
    background-color: #232629;
    border: 1px solid #76797c;
}

#InputAnalysisWidget QTabBar::tab {
    background-color: #31363b;
    border: 1px solid #76797c;
    color: #eff0f1;
    padding: 6px 12px;
}

#InputAnalysisWidget QTabBar::tab:selected {
    background-color: #232629;
    border-bottom-color: #232629;
}

#InputAnalysisWidget QTableView {
    alternate-background-color: #2b3035;
    background-color: #232629;
    border: 1px solid #76797c;
    border-radius: 4px;
    color: #eff0f1;
    gridline-color: #31363b;
    selection-background-color: darkgreen;
    selection-color: #eff0f1;
}

#InputAnalysisWidget QTableView::item {
    padding: 4px;
}

#InputAnalysisWidget QHeaderView {
    background-color: #31363b;
}

#InputAnalysisWidget QHeaderView::section {
    background-color: #31363b;
    border: 1px solid #76797c;
    color: #eff0f1;
    padding: 4px;
}

#InputAnalysisWidget QTableCornerButton::section {
    background-color: #31363b;
    border: 1px solid #76797c;
}

#InputAnalysisWidget QScrollBar:vertical {
    background: #232629;
    width: 15px;
}

#InputAnalysisWidget QScrollBar::handle:vertical {
    background: #76797c;
    min-height: 20px;
}
)");
}

class NumericTableItem : public QTableWidgetItem {
public:
  explicit NumericTableItem(uint64_t value)
      : QTableWidgetItem(QString::number(value)) {
    setData(Qt::UserRole, QVariant::fromValue<qulonglong>(value));
  }

  bool operator<(const QTableWidgetItem &other) const override {
    return data(Qt::UserRole).toULongLong() <
           other.data(Qt::UserRole).toULongLong();
  }
};

void formatSizeColumn(MapTableView *table, int column, const QString &label,
                      const MapOptions *options) {
  std::vector<uint64_t> values;
  values.reserve(table->rowCount());
  for (int row = 0; row < table->rowCount(); ++row) {
    const auto *item = table->item(row, column);
    if (item)
      values.push_back(item->data(Qt::UserRole).toULongLong());
  }

  const auto unit = Util::getSizeUnit(values);
  if (auto *header = table->horizontalHeaderItem(column))
    header->setText(Util::getSizeHeader(label, unit));
  for (int row = 0; row < table->rowCount(); ++row) {
    auto *item = table->item(row, column);
    if (!item)
      continue;
    const uint64_t value = item->data(Qt::UserRole).toULongLong();
    item->setText(Util::formatSize(value, unit, options));
    item->setToolTip(Util::formatExactBytes(value, options));
  }
}

class HexTableItem : public QTableWidgetItem {
public:
  explicit HexTableItem(uint64_t value) : QTableWidgetItem(formatHex(value)) {
    setData(Qt::UserRole, QVariant::fromValue<qulonglong>(value));
  }

  bool operator<(const QTableWidgetItem &other) const override {
    return data(Qt::UserRole).toULongLong() <
           other.data(Qt::UserRole).toULongLong();
  }
};

class ColumnWrapDelegate : public QStyledItemDelegate {
public:
  ColumnWrapDelegate(QSet<int> wrapColumns, QObject *parent)
      : QStyledItemDelegate(parent), WrapColumns(std::move(wrapColumns)) {}

  void initStyleOption(QStyleOptionViewItem *option,
                       const QModelIndex &index) const override {
    QStyledItemDelegate::initStyleOption(option, index);
    if (WrapColumns.contains(index.column())) {
      option->features |= QStyleOptionViewItem::WrapText;
      option->textElideMode = Qt::ElideNone;
      return;
    }
    option->textElideMode = Qt::ElideRight;
  }

private:
  QSet<int> WrapColumns;
};

uint64_t paddingSize(const DMFX::MapData::Padding &padding) {
  if (padding.end_offset < padding.start_offset)
    return 0;
  return padding.end_offset - padding.start_offset;
}

} // namespace

DMFX::InputAnalysisGridLayout::InputAnalysisGridLayout(
    const MapConfig *config, DMFX::DMFXInfo *DInfo, MapOptions *options,
    const DMFX::MapData *mapData)
    : QGridLayout(), Config(config), Options(options), MapData(mapData) {
  Q_UNUSED(DInfo);
  AddWaitSpinner("Load Input Analysis", Config);
  prepareLayout();
  populateTables();
}

QWidget *DMFX::InputAnalysisGridLayout::getInputAnalysisWidget() const {
  return InputAnalysisWidget;
}

bool DMFX::InputAnalysisGridLayout::hasData() const {
  return MapData && (!MapData->getInputTableVector().empty() ||
                     !MapData->getInputAnalysisInputSectionVector().empty() ||
                     !MapData->getInputAnalysisResolvedSymbolVector().empty());
}

void DMFX::InputAnalysisGridLayout::prepareLayout() {
  InputAnalysisWidget = new QWidget();
  InputAnalysisWidget->setObjectName("InputAnalysisWidget");
  InputAnalysisWidget->setStyleSheet(inputAnalysisDarkStyleSheet());
  InputAnalysisWidget->setLayout(this);
  InputTabs = new MapTabWidget();
  DetailTabs = new MapTabWidget();
  SectionSummaryChartView = new QChartView(InputAnalysisWidget);
  AllInputsTree = new QTreeWidget(InputAnalysisWidget);
  AllInputsTable = new MapTableView(InputAnalysisWidget);
  ArchiveInputsTable = new MapTableView(InputAnalysisWidget);
  ObjectInputsTable = new MapTableView(InputAnalysisWidget);
  InputSectionTable = new MapTableView(InputAnalysisWidget);
  OutputSectionTable = new MapTableView(InputAnalysisWidget);
  SymbolTable = new MapTableView(InputAnalysisWidget);

  Tables = {AllInputsTable,    ArchiveInputsTable, ObjectInputsTable,
            InputSectionTable, OutputSectionTable, SymbolTable};

  SectionSummaryChartView->setRenderHint(QPainter::Antialiasing);
  SectionSummaryChartView->setMinimumHeight(240);
  AllInputsTree->setColumnCount(1);
  AllInputsTree->setHeaderLabels({"Input Files"});
  AllInputsTree->setSelectionMode(QAbstractItemView::ExtendedSelection);
  AllInputsTree->setAlternatingRowColors(true);
  AllInputsTree->setTextElideMode(Qt::ElideRight);
  AllInputsTree->setWordWrap(true);

  configureTable(AllInputsTable, {"Archive", "Input File", "Size (Bytes)",
                                  "Sections", "Symbols"});
  configureTable(ArchiveInputsTable, {"Archive", "Input File", "Size (Bytes)",
                                      "Sections", "Symbols"});
  configureTable(ObjectInputsTable, {"Archive", "Input File", "Size (Bytes)",
                                     "Sections", "Symbols"});
  configureTable(InputSectionTable,
                 {"Input Section", "Input File", "Archive", "Output Section",
                  "Size (Bytes)", "VMA", "LMA", "Type", "Flags"});
  configureTable(OutputSectionTable,
                 {"Output Section", "Size (Bytes)", "VMA", "LMA", "Type",
                  "Flags", "Input Sections"});
  configureTable(SymbolTable,
                 {"Symbol", "Type", "Size (Bytes)", "Value", "Input File",
                  "Archive", "Input Section", "Output Section"});
  enableWrapForColumns(AllInputsTable,
                       {static_cast<int>(InputFileColumn::Archive),
                        static_cast<int>(InputFileColumn::InputFile)});
  enableWrapForColumns(ArchiveInputsTable,
                       {static_cast<int>(InputFileColumn::Archive),
                        static_cast<int>(InputFileColumn::InputFile)});
  enableWrapForColumns(ObjectInputsTable,
                       {static_cast<int>(InputFileColumn::Archive),
                        static_cast<int>(InputFileColumn::InputFile)});
  enableWrapForColumns(InputSectionTable,
                       {static_cast<int>(InputSectionColumn::Archive),
                        static_cast<int>(InputSectionColumn::InputFile)});
  enableWrapForColumns(SymbolTable,
                       {static_cast<int>(SymbolColumn::Archive),
                        static_cast<int>(SymbolColumn::InputFile)});

  addTab(InputTabs, AllInputsTree, "&All Inputs");
  addTab(InputTabs, ArchiveInputsTable, "A&rchive Inputs");
  addTab(InputTabs, ObjectInputsTable, "O&bject File Inputs");
  QObject::connect(InputTabs, &QTabWidget::currentChanged, InputAnalysisWidget,
                   [this](int index) {
                     populateInputTable(InputTabs->widget(index));
                     if (auto *table = qobject_cast<MapTableView *>(
                             InputTabs->widget(index)))
                       applyFilterToTable(table, FilterPattern);
                   });
  QObject::connect(AllInputsTree, &QTreeWidget::itemClicked,
                   InputAnalysisWidget,
                   [this](QTreeWidgetItem *item, int column) {
                     handleInputItemClicked(item, column);
                   });
  QObject::connect(
      ArchiveInputsTable, &QTableWidget::cellClicked, InputAnalysisWidget,
      [this](int row, int column) {
        Q_UNUSED(column);
        if (ArchiveInputsTable->selectionModel()->selectedRows().size() > 1)
          return;
        if (auto *item = ArchiveInputsTable->item(row, 0))
          updateInputSelection(
              {static_cast<uint32_t>(item->data(inputIDRole).toULongLong())});
      });
  QObject::connect(
      ObjectInputsTable, &QTableWidget::cellClicked, InputAnalysisWidget,
      [this](int row, int column) {
        Q_UNUSED(column);
        if (ObjectInputsTable->selectionModel()->selectedRows().size() > 1)
          return;
        if (auto *item = ObjectInputsTable->item(row, 0))
          updateInputSelection(
              {static_cast<uint32_t>(item->data(inputIDRole).toULongLong())});
      });
  addTab(DetailTabs, InputSectionTable, "I&nput Sections");
  addTab(DetailTabs, OutputSectionTable, "&Output Sections");
  addTab(DetailTabs, SymbolTable, "&Symbols");
  QObject::connect(
      DetailTabs, &QTabWidget::currentChanged, InputAnalysisWidget,
      [this](int index) { populateDetailTable(DetailTabs->widget(index)); });
  DetailTabs->setCurrentWidget(OutputSectionTable);

  addWidget(InputTabs, 1, 0);
  addWidget(SectionSummaryChartView, 1, 1);
  addWidget(DetailTabs, 2, 0, 1, 2);
  setContentsMargins(0, 0, 0, 0);
  setColumnStretch(0, 3);
  setColumnStretch(1, 2);
  setRowStretch(1, 1);
  setRowStretch(2, 2);
}

void DMFX::InputAnalysisGridLayout::configureTable(
    MapTableView *table, const QStringList &headers) const {
  table->setColumnCount(headers.size());
  table->setHorizontalHeaderLabels(headers);
  table->setAlternatingRowColors(true);
  table->setEditTriggers(QAbstractItemView::NoEditTriggers);
  table->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  table->setSelectionBehavior(QAbstractItemView::SelectRows);
  table->setSortingEnabled(true);
  table->setTextElideMode(Qt::ElideRight);
  table->setWordWrap(true);
  table->verticalHeader()->setVisible(true);
  table->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
  table->horizontalHeader()->setMinimumSectionSize(48);
  table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  table->horizontalHeader()->setStretchLastSection(false);
}

void DMFX::InputAnalysisGridLayout::enableWrapForColumns(
    MapTableView *table, QSet<int> columns) const {
  table->setItemDelegate(new ColumnWrapDelegate(std::move(columns), table));
}

void DMFX::InputAnalysisGridLayout::addTab(MapTabWidget *tabs, QWidget *widget,
                                           const QString &title) {
  tabs->addTab(widget, title);
}

void DMFX::InputAnalysisGridLayout::populateTables() {
  if (!MapData)
    return;

  populateSectionSummaryTable();
  populateVisibleInputTable();
  populateVisibleDetailTable();
}

void DMFX::InputAnalysisGridLayout::populateVisibleInputTable() {
  populateInputTable(InputTabs->currentWidget());
}

void DMFX::InputAnalysisGridLayout::populateInputTable(QWidget *widget) {
  if (!MapData)
    return;

  if (widget == AllInputsTree && AllInputsTablePopulated)
    return;
  if (widget == ArchiveInputsTable && ArchiveInputsTablePopulated)
    return;
  if (widget == ObjectInputsTable && ObjectInputsTablePopulated)
    return;

  if (widget == AllInputsTree) {
    populateAllInputsTree();
    return;
  }

  populateInputTables();
}

void DMFX::InputAnalysisGridLayout::populateAllInputsTree() {
  AddWaitSpinner("Load All Inputs", Config);
  InputTreeItemIDs.clear();
  InputTreeItemByPath.clear();
  AllInputsTree->clear();

  const auto &inputs = MapData->getInputTableVector();
  for (size_t inputIndex = 0; inputIndex < inputs.size(); ++inputIndex) {
    const QString path =
        normalizedInputPath(MapData, static_cast<uint32_t>(inputIndex));
    if (path.isEmpty())
      continue;
    addInputPathTreeItem(static_cast<uint32_t>(inputIndex), path);
  }

  AllInputsTree->expandToDepth(0);
  AllInputsTree->sortItems(0, Qt::AscendingOrder);
  AllInputsTablePopulated = true;
}

void DMFX::InputAnalysisGridLayout::populateVisibleDetailTable(bool force) {
  populateDetailTable(DetailTabs->currentWidget(), force);
}

void DMFX::InputAnalysisGridLayout::populateDetailTable(QWidget *widget,
                                                        bool force) {
  AddWaitSpinner("Load Input Analysis Table", Config);

  MapTableView *table = nullptr;
  if (widget == InputSectionTable) {
    force = force || InputSectionTableFilterDirty;
    if (force) {
      clearTable(InputSectionTable);
      InputSectionTablePopulated = false;
    }
    populateInputSectionTable();
    table = InputSectionTable;
    InputSectionTableFilterDirty = false;
  } else if (widget == OutputSectionTable) {
    force = force || OutputSectionTableFilterDirty;
    if (force) {
      clearTable(OutputSectionTable);
      OutputSectionTablePopulated = false;
    }
    populateOutputSectionTable();
    table = OutputSectionTable;
    OutputSectionTableFilterDirty = false;
  } else if (widget == SymbolTable) {
    force = force || SymbolTableFilterDirty;
    if (force) {
      clearTable(SymbolTable);
      SymbolTablePopulated = false;
    }
    populateSymbolTable();
    table = SymbolTable;
    SymbolTableFilterDirty = false;
  }

  if (table)
    applyFilterToTable(table, FilterPattern);
}

void DMFX::InputAnalysisGridLayout::clearTable(MapTableView *table) {
  table->setSortingEnabled(false);
  table->clearContents();
  table->setRowCount(0);
}

void DMFX::InputAnalysisGridLayout::populateSectionSummaryTable() {
  if (!MapData || !SectionSummaryChartView)
    return;

  const auto outputSections = selectedOutputSections();
  std::array<uint64_t, 7> sectionSizes{};
  std::unordered_map<std::string, uint64_t> sectionTotalsByName;

  for (const auto *outputSection : outputSections) {
    if (!outputSection)
      continue;
    const auto sectionType = MapData->getSectionType(*outputSection);
    if (sectionType == DMFX::MapData::Debug ||
        sectionType == DMFX::MapData::Ignore)
      continue;
    const auto index = static_cast<size_t>(sectionType);
    if (index >= sectionSizes.size())
      continue;

    sectionSizes[index] += outputSection->output_section_size;
    sectionTotalsByName[MapData->getSectionTypeString(sectionType)] +=
        outputSection->output_section_size;
  }

  auto sizeFactorSource = sectionTotalsByName;
  if (SelectedInputIDs.empty()) {
    const auto globalTotals = MapData->getOutputSectionSizeTotalsByType();
    for (const auto &entry : globalTotals) {
      if (entry.first == DMFX::MapData::Ignore)
        continue;
      sizeFactorSource[MapData->getSectionTypeString(entry.first)] =
          entry.second;
    }
  }

  const int sizeFactor = ChartSupport::getSizeFactor(
      ChartSupport::getValuesFromMap(sizeFactorSource));
  const QString sizeUnit =
      toQString(ChartSupport::getUnitFromFactor(sizeFactor));
  const int precision = Options ? Options->getPrecision() : 2;

  auto *pieSeries = new MapPieSeries();
  pieSeries->setName("Input Size Summary");
  for (size_t index = 0; index < sectionSizes.size(); ++index) {
    const auto sectionType = static_cast<DMFX::MapData::SectionType>(index);
    const uint64_t sectionSize = sectionSizes[index];
    if (sectionSize == 0 || sectionType == DMFX::MapData::Debug ||
        sectionType == DMFX::MapData::Ignore)
      continue;

    const QString sectionName =
        toQString(MapData->getSectionTypeString(sectionType));
    const double displaySize =
        static_cast<double>(sectionSize) / static_cast<double>(sizeFactor);
    auto *slice =
        pieSeries->append(sectionName, static_cast<qreal>(sectionSize));
    slice->setLabelVisible(true);
    slice->setLabel(QStringLiteral("%1:%2")
                        .arg(sectionName)
                        .arg(QString::number(displaySize, 'f', precision)));
    slice->setProperty("sectionType", static_cast<int>(sectionType));
  }
  pieSeries->setLabelsVisible(true);
  pieSeries->setLabelsPosition(QPieSlice::LabelInsideNormal);
  if (Options)
    pieSeries->setPieSize(Options->getPieSize());

  QObject::connect(
      pieSeries, &QPieSeries::clicked, InputAnalysisWidget,
      [this](QPieSlice *slice) { onSectionSummarySliceClicked(slice); });

  auto *chart = new QChart();
  chart->addSeries(pieSeries);
  chart->legend()->setVisible(true);
  chart->legend()->setAlignment(Qt::AlignBottom);
  chart->layout()->setContentsMargins(0, 2, 1, 2);
  chart->setBackgroundRoundness(5);
  chart->setTitle(QStringLiteral("Input Size Summary (%1) "
                                 "(Click to Update for Type)")
                      .arg(sizeUnit));
  if (Options) {
    chart->setAnimationOptions(
        static_cast<QChart::AnimationOptions>(Options->getAnimations()));
    chart->setTheme(static_cast<QChart::ChartTheme>(Options->getTheme()));
  } else {
    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->setTheme(QChart::ChartThemeDark);
  }

  auto *oldChart = SectionSummaryChartView->chart();
  SectionSummaryChartView->setChart(chart);
  delete oldChart;
}

void DMFX::InputAnalysisGridLayout::populateInputTables() {
  AddWaitSpinner("Load Input Analysis Inputs", Config);

  const auto &inputs = MapData->getInputTableVector();
  std::unordered_map<uint32_t, uint64_t> sectionCounts;
  std::unordered_map<uint32_t, uint64_t> symbolCounts;

  for (const auto &inputSection : MapData->getInputAnalysisInputSectionVector())
    ++sectionCounts[inputSection.input_file_id];
  for (const auto &symbol : MapData->getInputAnalysisResolvedSymbolVector())
    ++symbolCounts[symbol.input_file_id];

  auto addInputRow = [&](MapTableView *table, int row, size_t inputIndex,
                         const InputTable &input) {
    setStringItem(table, row, static_cast<int>(InputFileColumn::Archive),
                  toQString(MapData->getArchiveName(input)));
    setStringItem(table, row, static_cast<int>(InputFileColumn::InputFile),
                  toQString(MapData->getInputFileName(input)));
    setNumberItem(table, row, static_cast<int>(InputFileColumn::Size),
                  input.input_file_size);
    setNumberItem(table, row, static_cast<int>(InputFileColumn::Sections),
                  sectionCounts[static_cast<uint32_t>(inputIndex)]);
    setNumberItem(table, row, static_cast<int>(InputFileColumn::Symbols),
                  symbolCounts[static_cast<uint32_t>(inputIndex)]);
    if (auto *item = table->item(row, 0))
      item->setData(inputIDRole, QVariant::fromValue<qulonglong>(inputIndex));
  };

  const bool populateAllInputs = InputTabs->currentWidget() == AllInputsTable;
  const bool populateArchiveInputs =
      InputTabs->currentWidget() == ArchiveInputsTable;
  const bool populateObjectInputs =
      InputTabs->currentWidget() == ObjectInputsTable;

  if (populateAllInputs) {
    clearTable(AllInputsTable);
    AllInputsTable->setRowCount(inputs.size());
  }
  if (populateArchiveInputs)
    clearTable(ArchiveInputsTable);
  if (populateObjectInputs)
    clearTable(ObjectInputsTable);

  int archiveRow = 0;
  int objectRow = 0;
  for (size_t inputIndex = 0; inputIndex < inputs.size(); ++inputIndex) {
    const auto &input = inputs[inputIndex];
    if (populateAllInputs)
      addInputRow(AllInputsTable, static_cast<int>(inputIndex), inputIndex,
                  input);

    if (input.archive_file_entry_id != 0) {
      if (populateArchiveInputs) {
        ArchiveInputsTable->insertRow(archiveRow);
        addInputRow(ArchiveInputsTable, archiveRow++, inputIndex, input);
      }
    } else if (populateObjectInputs &&
               !MapData->getInputFileName(input).empty()) {
      ObjectInputsTable->insertRow(objectRow);
      addInputRow(ObjectInputsTable, objectRow++, inputIndex, input);
    }
  }

  if (populateAllInputs) {
    formatSizeColumn(AllInputsTable, static_cast<int>(InputFileColumn::Size),
                     "Size", Options);
    AllInputsTable->setSortingEnabled(true);
    AllInputsTablePopulated = true;
  }
  if (populateArchiveInputs) {
    formatSizeColumn(ArchiveInputsTable,
                     static_cast<int>(InputFileColumn::Size), "Size", Options);
    ArchiveInputsTable->setSortingEnabled(true);
    ArchiveInputsTablePopulated = true;
  }
  if (populateObjectInputs) {
    formatSizeColumn(ObjectInputsTable, static_cast<int>(InputFileColumn::Size),
                     "Size", Options);
    ObjectInputsTable->setSortingEnabled(true);
    ObjectInputsTablePopulated = true;
  }
}

void DMFX::InputAnalysisGridLayout::addInputPathTreeItem(uint32_t inputID,
                                                         const QString &path) {
  const QStringList pathParts =
      path.split(QLatin1Char('/'), Qt::SkipEmptyParts);
  if (pathParts.isEmpty())
    return;

  QTreeWidgetItem *parent = nullptr;
  QString itemPath;
  for (const QString &pathPart : pathParts) {
    if (pathPart.isEmpty())
      continue;
    itemPath += QLatin1Char('/') + pathPart;
    auto itemIt = InputTreeItemByPath.find(itemPath);
    QTreeWidgetItem *item =
        itemIt == InputTreeItemByPath.end() ? nullptr : itemIt->second;
    if (!item) {
      item = parent ? new QTreeWidgetItem(parent)
                    : new QTreeWidgetItem(AllInputsTree);
      item->setText(0, pathPart);
      InputTreeItemByPath.emplace(itemPath, item);
    }
    item->setToolTip(0, itemPath);
    parent = item;
  }

  if (!parent)
    return;
  InputTreeItemIDs[parent].push_back(inputID);
  parent->setData(0, inputIDRole, QVariant::fromValue<qulonglong>(inputID));
}

QTreeWidgetItem *
DMFX::InputAnalysisGridLayout::findInputTreeChild(QTreeWidgetItem *parent,
                                                  const QString &name) const {
  const int childCount =
      parent ? parent->childCount() : AllInputsTree->topLevelItemCount();
  for (int index = 0; index < childCount; ++index) {
    QTreeWidgetItem *child =
        parent ? parent->child(index) : AllInputsTree->topLevelItem(index);
    if (child && child->text(0) == name)
      return child;
  }
  return nullptr;
}

QTreeWidgetItem *DMFX::InputAnalysisGridLayout::findInputTreeItemByPath(
    const QString &path) const {
  const QStringList pathParts =
      path.split(QLatin1Char('/'), Qt::SkipEmptyParts);
  if (pathParts.isEmpty())
    return nullptr;

  QTreeWidgetItem *item = nullptr;
  QString itemPath;
  for (const QString &pathPart : pathParts) {
    itemPath += QLatin1Char('/') + pathPart;
    const auto itemIt = InputTreeItemByPath.find(itemPath);
    if (itemIt == InputTreeItemByPath.end())
      return nullptr;
    item = itemIt->second;
  }
  return item;
}

void DMFX::InputAnalysisGridLayout::dumpInputTreeItemForTesting(
    QString &output, QTreeWidgetItem *item, int depth) const {
  if (!item)
    return;

  output += QString(depth * 2, QLatin1Char(' '));
  output += item->text(0);
  output += QLatin1Char('\n');
  for (int childIndex = 0; childIndex < item->childCount(); ++childIndex)
    dumpInputTreeItemForTesting(output, item->child(childIndex), depth + 1);
}

QString DMFX::InputAnalysisGridLayout::dumpInputTreeForTesting() const {
  const_cast<DMFX::InputAnalysisGridLayout *>(this)->populateAllInputsTree();

  QString output;
  for (int index = 0; index < AllInputsTree->topLevelItemCount(); ++index)
    dumpInputTreeItemForTesting(output, AllInputsTree->topLevelItem(index), 0);
  return output;
}

bool DMFX::InputAnalysisGridLayout::clickInputTreePathForTesting(
    const QString &path) {
  populateAllInputsTree();
  QTreeWidgetItem *item = findInputTreeItemByPath(path);
  if (!item)
    return false;

  InputTabs->setCurrentWidget(AllInputsTree);
  AllInputsTree->clearSelection();
  item->setSelected(true);
  handleInputItemClicked(item, 0);
  return true;
}

bool DMFX::InputAnalysisGridLayout::selectInputTreePathsForTesting(
    const QStringList &paths) {
  populateAllInputsTree();
  InputTabs->setCurrentWidget(AllInputsTree);
  AllInputsTree->clearSelection();

  bool selectedAllPaths = true;
  for (const QString &path : paths) {
    QTreeWidgetItem *item = findInputTreeItemByPath(path);
    if (!item) {
      selectedAllPaths = false;
      continue;
    }
    item->setSelected(true);
  }
  updateViewForSelectedInputs();
  return selectedAllPaths;
}

QString DMFX::InputAnalysisGridLayout::dumpSelectedInputIDsForTesting() const {
  std::vector<uint32_t> inputIDs = SelectedInputIDs;
  std::sort(inputIDs.begin(), inputIDs.end());
  inputIDs.erase(std::unique(inputIDs.begin(), inputIDs.end()), inputIDs.end());

  QStringList values;
  for (uint32_t inputID : inputIDs)
    values << QString::number(inputID);
  return values.join(QStringLiteral(","));
}

void DMFX::InputAnalysisGridLayout::collectInputIDsFromTreeItem(
    QTreeWidgetItem *item, std::vector<uint32_t> &inputIDs,
    std::unordered_set<uint32_t> &seenInputIDs, bool includeSelf,
    bool visibleOnly) const {
  if (!item || (visibleOnly && item->isHidden()))
    return;

  if (includeSelf) {
    const auto itemIDs = InputTreeItemIDs.find(item);
    if (itemIDs != InputTreeItemIDs.end()) {
      for (uint32_t inputID : itemIDs->second) {
        if (seenInputIDs.insert(inputID).second)
          inputIDs.push_back(inputID);
      }
    }
  }

  for (int childIndex = 0; childIndex < item->childCount(); ++childIndex)
    collectInputIDsFromTreeItem(item->child(childIndex), inputIDs, seenInputIDs,
                                /*includeSelf*/ true, visibleOnly);
}

bool DMFX::InputAnalysisGridLayout::filterInputTreeItem(QTreeWidgetItem *item,
                                                        const QString &pattern,
                                                        bool ancestorMatched,
                                                        bool *matched) {
  if (!item)
    return false;

  const bool itemMatches =
      pattern.isEmpty() ||
      Util::matchesPattern(item->text(0), pattern,
                           Util::SearchMatchMode::Substring,
                           Qt::CaseInsensitive) ||
      Util::matchesPattern(item->toolTip(0), pattern,
                           Util::SearchMatchMode::Substring,
                           Qt::CaseInsensitive);
  bool descendantMatches = false;
  for (int childIndex = 0; childIndex < item->childCount(); ++childIndex) {
    descendantMatches =
        filterInputTreeItem(item->child(childIndex), pattern,
                            ancestorMatched || itemMatches, matched) ||
        descendantMatches;
  }

  const bool rowMatches = itemMatches || ancestorMatched || descendantMatches;
  item->setHidden(!rowMatches);
  if (!pattern.isEmpty() && itemMatches) {
    if (matched)
      *matched = true;
    for (QTreeWidgetItem *parent = item->parent(); parent;
         parent = parent->parent())
      AllInputsTree->expandItem(parent);
  }
  return itemMatches || descendantMatches;
}

void DMFX::InputAnalysisGridLayout::handleInputItemClicked(
    QTreeWidgetItem *item, int column) {
  Q_UNUSED(column);
  if (!item || AllInputsTree->selectedItems().size() > 1)
    return;
  std::vector<uint32_t> inputIDs;
  std::unordered_set<uint32_t> seenInputIDs;
  collectInputIDsFromTreeItem(item, inputIDs, seenInputIDs,
                              /*includeSelf*/ item->childCount() == 0,
                              /*visibleOnly*/ true);
  updateInputSelection(std::move(inputIDs));
}

void DMFX::InputAnalysisGridLayout::updateViewForSelectedInputs() {
  updateInputSelection(selectedInputIDs());
}

void DMFX::InputAnalysisGridLayout::updateInputSelection(
    std::vector<uint32_t> inputIDs) {
  SelectedInputIDs = std::move(inputIDs);
  SelectedInputSections =
      MapData->getInputAnalysisInputSectionsForInputs(SelectedInputIDs);
  SelectedSymbols =
      MapData->getInputAnalysisResolvedSymbolsForInputs(SelectedInputIDs);
  SelectedSectionType = -1;
  markDetailTablesDirty();
  populateSectionSummaryTable();
  populateVisibleDetailTable(true);
}

std::vector<uint32_t> DMFX::InputAnalysisGridLayout::selectedInputIDs() const {
  if (InputTabs->currentWidget() == AllInputsTree) {
    std::vector<uint32_t> inputIDs;
    std::unordered_set<uint32_t> seenInputIDs;
    for (auto *item : AllInputsTree->selectedItems()) {
      if (!item)
        continue;
      collectInputIDsFromTreeItem(item, inputIDs, seenInputIDs,
                                  /*includeSelf*/ true,
                                  /*visibleOnly*/ false);
    }
    if (!inputIDs.empty())
      return inputIDs;
  } else if (auto *inputTable =
                 qobject_cast<MapTableView *>(InputTabs->currentWidget())) {
    std::vector<uint32_t> inputIDs;
    for (const auto &index : inputTable->selectionModel()->selectedRows()) {
      if (auto *item = inputTable->item(index.row(), 0))
        inputIDs.push_back(
            static_cast<uint32_t>(item->data(inputIDRole).toULongLong()));
    }
    if (!inputIDs.empty())
      return inputIDs;
  }

  if (!SelectedInputIDs.empty())
    return SelectedInputIDs;

  std::vector<uint32_t> inputIDs;
  const auto &inputs = MapData->getInputTableVector();
  inputIDs.reserve(inputs.size());
  for (size_t index = 0; index < inputs.size(); ++index)
    inputIDs.push_back(static_cast<uint32_t>(index));
  return inputIDs;
}

const std::vector<InputSection> &
DMFX::InputAnalysisGridLayout::selectedInputSections() const {
  if (!SelectedInputIDs.empty())
    return SelectedInputSections;
  return MapData->getInputAnalysisInputSectionVector();
}

const std::vector<Symbol> &
DMFX::InputAnalysisGridLayout::selectedSymbols() const {
  if (!SelectedInputIDs.empty())
    return SelectedSymbols;
  return MapData->getInputAnalysisResolvedSymbolVector();
}

std::vector<const OutputSection *>
DMFX::InputAnalysisGridLayout::selectedOutputSections() const {
  if (!SelectedInputIDs.empty())
    return MapData->getInputAnalysisOutputSectionsForInputs(SelectedInputIDs);
  return MapData->getInputAnalysisOutputSectionVector();
}

void DMFX::InputAnalysisGridLayout::populateInputSectionTable() {
  if (InputSectionTablePopulated)
    return;
  InputSectionTablePopulated = true;

  const auto &inputSections = selectedInputSections();
  InputSectionTable->setSortingEnabled(false);
  InputSectionTable->setRowCount(0);

  int row = 0;
  for (const auto &inputSection : inputSections) {
    const auto *outputSection =
        MapData->getOutputSectionFromID(inputSection.output_section_id);
    const auto sectionType = outputSection
                                 ? MapData->getSectionType(*outputSection)
                                 : DMFX::MapData::Ignore;
    if (SelectedSectionType >= 0 &&
        static_cast<int>(sectionType) != SelectedSectionType)
      continue;

    InputSectionTable->insertRow(row);
    setStringItem(InputSectionTable, row,
                  static_cast<int>(InputSectionColumn::Section),
                  inputSectionName(inputSection.input_section_id));
    setStringItem(InputSectionTable, row,
                  static_cast<int>(InputSectionColumn::InputFile),
                  inputFileName(inputSection.input_file_id));
    setStringItem(InputSectionTable, row,
                  static_cast<int>(InputSectionColumn::Archive),
                  archiveName(inputSection.input_file_id));
    setStringItem(InputSectionTable, row,
                  static_cast<int>(InputSectionColumn::OutputSection),
                  outputSectionName(inputSection.output_section_id));
    setNumberItem(InputSectionTable, row,
                  static_cast<int>(InputSectionColumn::Size),
                  inputSection.section_size);
    setHexItem(InputSectionTable, row,
               static_cast<int>(InputSectionColumn::VMA),
               inputSection.virtual_address);
    setHexItem(InputSectionTable, row,
               static_cast<int>(InputSectionColumn::LMA),
               inputSection.physical_address);
    setStringItem(
        InputSectionTable, row, static_cast<int>(InputSectionColumn::Type),
        toQString(MapData->getELFTypeString(inputSection.elf_section_type)));
    setStringItem(
        InputSectionTable, row, static_cast<int>(InputSectionColumn::Flags),
        toQString(MapData->getFlagString(inputSection.elf_section_flag)));
    setRowSectionType(InputSectionTable, row, static_cast<int>(sectionType));
    ++row;
  }

  formatSizeColumn(InputSectionTable,
                   static_cast<int>(InputSectionColumn::Size), "Size", Options);
  InputSectionTable->setSortingEnabled(true);
}

void DMFX::InputAnalysisGridLayout::populateOutputSectionTable() {
  if (OutputSectionTablePopulated)
    return;
  OutputSectionTablePopulated = true;

  std::unordered_map<uint64_t, uint64_t> inputSectionCounts;
  for (const auto &inputSection : selectedInputSections())
    ++inputSectionCounts[inputSection.output_section_id];

  // Padding totals per output section, built once instead of rescanning
  // the whole padding vector for every output section.
  std::unordered_map<uint64_t, uint64_t> paddingByOutputSection;
  for (const auto &padding : MapData->getOutputSectionPaddingVector())
    paddingByOutputSection[padding.output_section_id] += paddingSize(padding);

  const auto outputSections = selectedOutputSections();
  OutputSectionTable->setSortingEnabled(false);
  OutputSectionTable->setRowCount(0);

  int row = 0;
  for (const auto *outputSection : outputSections) {
    if (!outputSection)
      continue;
    const auto sectionType = MapData->getSectionType(*outputSection);
    if (SelectedSectionType >= 0 &&
        static_cast<int>(sectionType) != SelectedSectionType)
      continue;
    const auto outputSectionID = static_cast<uint64_t>(
        outputSection - MapData->getOutputSectionVector().front());

    uint64_t outputSize = outputSection->output_section_size;
    const auto paddingIt = paddingByOutputSection.find(outputSectionID);
    if (paddingIt != paddingByOutputSection.end())
      outputSize += paddingIt->second;

    OutputSectionTable->insertRow(row);
    setStringItem(OutputSectionTable, row,
                  static_cast<int>(OutputSectionColumn::Section),
                  toQString(MapData->getOutputSectionName(*outputSection)));
    setNumberItem(OutputSectionTable, row,
                  static_cast<int>(OutputSectionColumn::Size), outputSize);
    setHexItem(OutputSectionTable, row,
               static_cast<int>(OutputSectionColumn::VMA),
               outputSection->virtual_address);
    setHexItem(OutputSectionTable, row,
               static_cast<int>(OutputSectionColumn::LMA),
               outputSection->physical_address);
    setStringItem(OutputSectionTable, row,
                  static_cast<int>(OutputSectionColumn::Type),
                  toQString(MapData->getELFTypeString(
                      outputSection->output_section_type)));
    setStringItem(OutputSectionTable, row,
                  static_cast<int>(OutputSectionColumn::Flags),
                  toQString(MapData->getFlagString(
                      outputSection->output_section_permissions)));
    setNumberItem(OutputSectionTable, row,
                  static_cast<int>(OutputSectionColumn::InputSections),
                  inputSectionCounts[outputSectionID]);
    setRowSectionType(OutputSectionTable, row, static_cast<int>(sectionType));
    ++row;
  }

  formatSizeColumn(OutputSectionTable,
                   static_cast<int>(OutputSectionColumn::Size), "Size",
                   Options);
  OutputSectionTable->setSortingEnabled(true);
}

void DMFX::InputAnalysisGridLayout::populateSymbolTable() {
  if (SymbolTablePopulated)
    return;
  SymbolTablePopulated = true;

  const auto &symbols = selectedSymbols();
  SymbolTable->setSortingEnabled(false);
  SymbolTable->setRowCount(0);

  int row = 0;
  for (const auto &symbol : symbols) {
    const auto *inputSection =
        MapData->getInputSectionFromID(symbol.input_section_id);
    const uint64_t outputSectionID =
        inputSection ? inputSection->output_section_id : 0;
    const auto *outputSection =
        inputSection ? MapData->getOutputSectionFromID(outputSectionID)
                     : nullptr;
    const auto sectionType = outputSection
                                 ? MapData->getSectionType(*outputSection)
                                 : DMFX::MapData::Ignore;
    if (SelectedSectionType >= 0 &&
        static_cast<int>(sectionType) != SelectedSectionType)
      continue;

    SymbolTable->insertRow(row);
    setStringItem(SymbolTable, row, static_cast<int>(SymbolColumn::Symbol),
                  toQString(MapData->getSymbolName(symbol)));
    setStringItem(SymbolTable, row, static_cast<int>(SymbolColumn::Type),
                  toQString(MapData->getSymbolTypeString(symbol)));
    setNumberItem(SymbolTable, row, static_cast<int>(SymbolColumn::Size),
                  symbol.symbol_size);
    setHexItem(SymbolTable, row, static_cast<int>(SymbolColumn::Value),
               symbol.symbol_value);
    setStringItem(SymbolTable, row, static_cast<int>(SymbolColumn::InputFile),
                  inputFileName(symbol.input_file_id));
    setStringItem(SymbolTable, row, static_cast<int>(SymbolColumn::Archive),
                  archiveName(symbol.input_file_id));
    setStringItem(
        SymbolTable, row, static_cast<int>(SymbolColumn::InputSection),
        inputSection ? inputSectionName(inputSection->input_section_id)
                     : QString());
    setStringItem(
        SymbolTable, row, static_cast<int>(SymbolColumn::OutputSection),
        inputSection ? outputSectionName(outputSectionID) : QString());
    setRowSectionType(SymbolTable, row, static_cast<int>(sectionType));
    ++row;
  }

  formatSizeColumn(SymbolTable, static_cast<int>(SymbolColumn::Size), "Size",
                   Options);
  SymbolTable->setSortingEnabled(true);
}

void DMFX::InputAnalysisGridLayout::setStringItem(MapTableView *table, int row,
                                                  int column,
                                                  const QString &value) const {
  auto *item = new QTableWidgetItem(value);
  table->setItem(row, column, item);
}

void DMFX::InputAnalysisGridLayout::setNumberItem(MapTableView *table, int row,
                                                  int column,
                                                  quint64 value) const {
  table->setItem(row, column, new NumericTableItem(value));
}

void DMFX::InputAnalysisGridLayout::setHexItem(MapTableView *table, int row,
                                               int column,
                                               quint64 value) const {
  table->setItem(row, column, new HexTableItem(value));
}

QString
DMFX::InputAnalysisGridLayout::inputFileName(uint32_t inputFileID) const {
  return toQString(MapData->getInputFileNameFromID(inputFileID));
}

QString DMFX::InputAnalysisGridLayout::archiveName(uint32_t inputFileID) const {
  return toQString(MapData->getArchiveNameFromInputFileID(inputFileID));
}

QString
DMFX::InputAnalysisGridLayout::inputSectionName(uint64_t inputSectionID) const {
  return toQString(
      MapData->getStringFromId(static_cast<uint32_t>(inputSectionID)));
}

QString DMFX::InputAnalysisGridLayout::outputSectionName(
    uint64_t outputSectionID) const {
  return toQString(MapData->getOutputSectionNameFromID(outputSectionID));
}

void DMFX::InputAnalysisGridLayout::setRowSectionType(MapTableView *table,
                                                      int row,
                                                      int sectionType) const {
  if (!table || row < 0 || row >= table->rowCount())
    return;

  QTableWidgetItem *rowItem = table->item(row, 0);
  if (!rowItem) {
    rowItem = new QTableWidgetItem();
    table->setItem(row, 0, rowItem);
  }

  rowItem->setData(sectionTypeRole, sectionType);
}

bool DMFX::InputAnalysisGridLayout::rowMatchesSectionTypeFilter(
    MapTableView *table, int row) const {
  if (!table || SelectedSectionType < 0)
    return true;

  const auto *rowItem = table->item(row, 0);
  if (!rowItem)
    return false;

  return rowItem->data(sectionTypeRole).toInt() == SelectedSectionType;
}

bool DMFX::InputAnalysisGridLayout::detailTableNeedsReload(
    MapTableView *table) const {
  if (table == InputSectionTable)
    return InputSectionTableFilterDirty;
  if (table == OutputSectionTable)
    return OutputSectionTableFilterDirty;
  if (table == SymbolTable)
    return SymbolTableFilterDirty;
  return false;
}

void DMFX::InputAnalysisGridLayout::markDetailTablesDirty() {
  InputSectionTableFilterDirty = true;
  OutputSectionTableFilterDirty = true;
  SymbolTableFilterDirty = true;
}

void DMFX::InputAnalysisGridLayout::applyFilterToVisibleTables(bool *matched) {
  if (auto *inputTable =
          qobject_cast<MapTableView *>(InputTabs->currentWidget()))
    applyFilterToTable(inputTable, FilterPattern, matched);

  auto *detailTable = qobject_cast<MapTableView *>(DetailTabs->currentWidget());
  if (!detailTable)
    return;

  populateDetailTable(detailTable, detailTableNeedsReload(detailTable));
  applyFilterToTable(detailTable, FilterPattern, matched);
}

void DMFX::InputAnalysisGridLayout::onSectionSummarySliceClicked(
    QPieSlice *slice) {
  if (!slice)
    return;

  const int sectionType = slice->property("sectionType").toInt();
  SelectedSectionType = sectionType;

  markDetailTablesDirty();
  populateVisibleDetailTable(true);
}

bool DMFX::InputAnalysisGridLayout::filterItems(const QString &pattern) {
  FilterPattern = pattern;
  bool matched = false;
  if (InputTabs->currentWidget() == AllInputsTree) {
    const QString trimmedPattern = pattern.trimmed();
    for (int index = 0; index < AllInputsTree->topLevelItemCount(); ++index) {
      filterInputTreeItem(AllInputsTree->topLevelItem(index), trimmedPattern,
                          /*ancestorMatched*/ false, &matched);
    }
  } else if (auto *inputTable =
                 qobject_cast<MapTableView *>(InputTabs->currentWidget())) {
    applyFilterToTable(inputTable, pattern, &matched);
  }
  return matched;
}

void DMFX::InputAnalysisGridLayout::resetFilterItems() {
  FilterPattern.clear();
  SelectedSectionType = -1;
  markDetailTablesDirty();
  filterItems(QString());
}

void DMFX::InputAnalysisGridLayout::applyFilterToTable(MapTableView *table,
                                                       const QString &pattern,
                                                       bool *matched) const {
  const QString trimmedPattern = pattern.trimmed();
  const bool applySectionTypeFilter = table == InputSectionTable ||
                                      table == OutputSectionTable ||
                                      table == SymbolTable;
  const bool hasActiveFilter =
      !trimmedPattern.isEmpty() ||
      (applySectionTypeFilter && SelectedSectionType >= 0);

  // Reuse text-matching settings while keeping category filtering separate.
  // Input Analysis still uses case-insensitive substring matching.
  const Util::PatternMatcher matcher(
      trimmedPattern, Util::SearchMatchMode::Substring, Qt::CaseInsensitive);
  for (int row = 0; row < table->rowCount(); ++row) {
    bool rowMatches =
        trimmedPattern.isEmpty() || matcher.matchesRow(table, row);
    if (rowMatches && applySectionTypeFilter)
      rowMatches = rowMatchesSectionTypeFilter(table, row);

    table->setRowHidden(row, !rowMatches);
    if (rowMatches && matched && hasActiveFilter)
      *matched = true;
  }
}

#include <dm/Layout/moc_InputAnalysisGridLayout.cpp>
