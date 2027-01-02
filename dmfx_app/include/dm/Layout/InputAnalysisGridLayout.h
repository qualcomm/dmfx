// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef DM_LAYOUT_INPUTANALYSISGRIDLAYOUT_H
#define DM_LAYOUT_INPUTANALYSISGRIDLAYOUT_H

#include <QGridLayout>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTreeWidgetItem>
#include <QVector>
#include <dm/Core/MapData.h>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class QWidget;
class QChartView;
class QPieSlice;
class QTreeWidget;

namespace DMFX {

class DMFXInfo;
class MapTableView;
class MapTabWidget;
class MapConfig;
class MapData;
class MapOptions;

class InputAnalysisGridLayout : public QGridLayout {
  Q_OBJECT

public:
  InputAnalysisGridLayout(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                          MapOptions *options, const DMFX::MapData *mapData);
  ~InputAnalysisGridLayout() override = default;

  QWidget *getInputAnalysisWidget() const;
  bool hasData() const;
  void resetFilterItems();
  QString dumpInputTreeForTesting() const;
  bool clickInputTreePathForTesting(const QString &path);
  bool selectInputTreePathsForTesting(const QStringList &paths);
  QString dumpSelectedInputIDsForTesting() const;

public slots:
  bool filterItems(const QString &pattern);
  void updateViewForSelectedInputs();

private:
  enum class SectionTypeColumn : int {
    Type,
    Sections,
    Size,
  };

  enum class InputFileColumn : int {
    Archive,
    InputFile,
    Size,
    Sections,
    Symbols,
  };

  enum class InputSectionColumn : int {
    Section,
    InputFile,
    Archive,
    OutputSection,
    Size,
    VMA,
    LMA,
    Type,
    Flags,
  };

  enum class OutputSectionColumn : int {
    Section,
    Size,
    VMA,
    LMA,
    Type,
    Flags,
    InputSections,
  };

  enum class SymbolColumn : int {
    Symbol,
    Type,
    Size,
    Value,
    InputFile,
    Archive,
    InputSection,
    OutputSection,
  };

  void prepareLayout();
  void populateTables();
  void populateSectionSummaryTable();
  void populateInputTables();
  void populateVisibleInputTable();
  void populateInputTable(QWidget *widget);
  void populateAllInputsTree();
  void populateInputSectionTable();
  void populateOutputSectionTable();
  void populateSymbolTable();
  void populateVisibleDetailTable(bool force = false);
  void populateDetailTable(QWidget *widget, bool force = false);
  void clearTable(MapTableView *table);
  void configureTable(MapTableView *table, const QStringList &headers) const;
  void enableWrapForColumns(MapTableView *table, QSet<int> columns) const;
  void addTab(MapTabWidget *tabs, QWidget *widget, const QString &title);
  void addInputPathTreeItem(uint32_t inputID, const QString &path);
  QTreeWidgetItem *findInputTreeChild(QTreeWidgetItem *parent,
                                      const QString &name) const;
  QTreeWidgetItem *findInputTreeItemByPath(const QString &path) const;
  void dumpInputTreeItemForTesting(QString &output, QTreeWidgetItem *item,
                                   int depth) const;
  void collectInputIDsFromTreeItem(QTreeWidgetItem *item,
                                   std::vector<uint32_t> &inputIDs,
                                   std::unordered_set<uint32_t> &seenInputIDs,
                                   bool includeSelf, bool visibleOnly) const;
  bool filterInputTreeItem(QTreeWidgetItem *item, const QString &pattern,
                           bool ancestorMatched, bool *matched);
  void handleInputItemClicked(QTreeWidgetItem *item, int column);
  void updateInputSelection(std::vector<uint32_t> inputIDs);
  std::vector<uint32_t> selectedInputIDs() const;
  const std::vector<InputSection> &selectedInputSections() const;
  const std::vector<Symbol> &selectedSymbols() const;
  std::vector<const OutputSection *> selectedOutputSections() const;
  void setStringItem(MapTableView *table, int row, int column,
                     const QString &value) const;
  void setNumberItem(MapTableView *table, int row, int column,
                     quint64 value) const;
  void setHexItem(MapTableView *table, int row, int column,
                  quint64 value) const;
  QString inputFileName(uint32_t inputFileID) const;
  QString archiveName(uint32_t inputFileID) const;
  QString inputSectionName(uint64_t inputSectionID) const;
  QString outputSectionName(uint64_t outputSectionID) const;
  void setRowSectionType(MapTableView *table, int row, int sectionType) const;
  bool rowMatchesSectionTypeFilter(MapTableView *table, int row) const;
  bool detailTableNeedsReload(MapTableView *table) const;
  void markDetailTablesDirty();
  void applyFilterToVisibleTables(bool *matched = nullptr);
  void onSectionSummarySliceClicked(QPieSlice *slice);
  void applyFilterToTable(MapTableView *table, const QString &pattern,
                          bool *matched = nullptr) const;

  QWidget *InputAnalysisWidget = nullptr;
  MapTabWidget *InputTabs = nullptr;
  MapTabWidget *DetailTabs = nullptr;
  QChartView *SectionSummaryChartView = nullptr;
  QTreeWidget *AllInputsTree = nullptr;
  MapTableView *AllInputsTable = nullptr;
  MapTableView *ArchiveInputsTable = nullptr;
  MapTableView *ObjectInputsTable = nullptr;
  MapTableView *InputSectionTable = nullptr;
  MapTableView *OutputSectionTable = nullptr;
  MapTableView *SymbolTable = nullptr;
  bool AllInputsTablePopulated = false;
  bool ArchiveInputsTablePopulated = false;
  bool ObjectInputsTablePopulated = false;
  bool InputSectionTablePopulated = false;
  bool OutputSectionTablePopulated = false;
  bool SymbolTablePopulated = false;
  bool InputSectionTableFilterDirty = false;
  bool OutputSectionTableFilterDirty = false;
  bool SymbolTableFilterDirty = false;
  QVector<MapTableView *> Tables;
  QString FilterPattern;
  int SelectedSectionType = -1;
  std::vector<uint32_t> SelectedInputIDs;
  std::vector<InputSection> SelectedInputSections;
  std::vector<Symbol> SelectedSymbols;
  std::unordered_map<QTreeWidgetItem *, std::vector<uint32_t>> InputTreeItemIDs;
  // Full-path index over AllInputsTree items so building/looking up deep
  // sibling-heavy trees is not O(siblings) per path component.
  std::unordered_map<QString, QTreeWidgetItem *> InputTreeItemByPath;

  const MapConfig *Config = nullptr;
  MapOptions *Options = nullptr;
  const DMFX::MapData *MapData = nullptr;
};

} // namespace DMFX

#endif // DM_LAYOUT_INPUTANALYSISGRIDLAYOUT_H
