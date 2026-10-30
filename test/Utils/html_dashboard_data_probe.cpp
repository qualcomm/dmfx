// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include <QApplication>
#include <QChartView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPieSeries>
#include <QTabWidget>
#include <QTableWidget>
#include <QTreeWidget>
#include <dm/Charts/ChartSupport.h>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Core/MemoryReportData.h>
#include <dm/Layout/InputAnalysisWindow.h>
#include <dm/Layout/InputSectionWindow.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/RulesWindow.h>
#include <dm/Layout/SegmentsWindow.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Layout/SymbolsWindow.h>
#include <dm/Widgets/MatchedInputSectionsTableView.h>
#include <dm/Widgets/RulesTableView.h>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <utility>

namespace {

QJsonObject
makeObject(std::initializer_list<std::pair<QString, QJsonValue>> fields) {
  QJsonObject object;
  for (const auto &field : fields)
    object.insert(field.first, field.second);
  return object;
}

QJsonObject snapshotTable(const QTableWidget &table, const QString &title) {
  QJsonArray headers;
  QList<int> columns;
  for (int column = 0; column < table.columnCount(); ++column) {
    const auto *header = table.horizontalHeaderItem(column);
    if (header && !header->text().isEmpty()) {
      headers.append(header->text());
      columns.append(column);
    }
  }
  QJsonArray rows;
  QJsonArray tooltips;
  for (int row = 0; row < table.rowCount(); ++row) {
    QJsonArray cells;
    QJsonArray tips;
    for (int column : columns) {
      const auto *item = table.item(row, column);
      cells.append(item ? item->text() : QString());
      tips.append(item ? item->toolTip() : QString());
    }
    rows.append(cells);
    tooltips.append(tips);
  }
  return makeObject({{"title", title},
                     {"headers", headers},
                     {"rows", rows},
                     {"tooltips", tooltips}});
}

QJsonArray snapshotTables(QWidget &window, const QString &title) {
  QJsonArray tables;
  for (auto *table : window.findChildren<QTableWidget *>())
    if (table->columnCount())
      tables.append(snapshotTable(*table, title));
  return tables;
}

QJsonObject snapshotTree(const QTreeWidgetItem &item) {
  QJsonArray children;
  for (int childIndex = 0; childIndex < item.childCount(); ++childIndex)
    children.append(snapshotTree(*item.child(childIndex)));
  return makeObject({{"text", item.text(0)}, {"children", children}});
}

QJsonObject snapshotAnalysis(DMFX::InputAnalysisWindow &window) {
  QJsonArray tables;
  QJsonArray tree;
  for (auto *tabs : window.findChildren<QTabWidget *>()) {
    const int originalIndex = tabs->currentIndex();
    for (int tabIndex = 0; tabIndex < tabs->count(); ++tabIndex) {
      tabs->setCurrentIndex(tabIndex);
      if (auto *table = qobject_cast<QTableWidget *>(tabs->widget(tabIndex)))
        tables.append(
            snapshotTable(*table, tabs->tabText(tabIndex).remove('&')));
      if (auto *inputs = qobject_cast<QTreeWidget *>(tabs->widget(tabIndex)))
        for (int row = 0; row < inputs->topLevelItemCount(); ++row)
          tree.append(snapshotTree(*inputs->topLevelItem(row)));
    }
    tabs->setCurrentIndex(originalIndex);
  }
  for (auto *view : window.findChildren<QChartView *>()) {
    for (auto *series : view->chart()->series()) {
      const auto *pie = qobject_cast<QPieSeries *>(series);
      if (!pie)
        continue;
      QJsonArray rows;
      QJsonArray tooltips;
      for (auto *slice : pie->slices()) {
        rows.append(QJsonArray{slice->label(),
                               QString::number(slice->value(), 'f', 0)});
        tooltips.append(QJsonArray{"", ""});
      }
      tables.append(
          makeObject({{"title", "Section Summary"},
                      {"headers", QJsonArray{"Section Type", "Size (Bytes)"}},
                      {"rows", rows},
                      {"tooltips", tooltips}}));
    }
  }
  return makeObject({{"tables", tables}, {"tree", tree}});
}

QJsonObject snapshotRules(DMFX::RulesWindow &window) {
  auto *rules = window.findChild<QTableWidget *>("RulesTable");
  auto *inputs = window.findChild<QTableWidget *>("MatchedInputSectionsTable");
  auto *symbols = window.findChild<QTableWidget *>("RuleSymbolsTable");
  auto *rulesView = window.findChild<DMFX::RulesTableView *>();
  auto *inputsView = window.findChild<DMFX::MatchedInputSectionsTableView *>();
  if (!rules || !inputs || !symbols || !rulesView || !inputsView)
    throw std::runtime_error("Rules tables are missing from the GUI");
  QJsonArray tables{snapshotTable(*rules, "Rules")};
  QJsonArray details;
  for (int ruleRow = 0; ruleRow < rules->rowCount(); ++ruleRow) {
    rulesView->handleRuleCellClick(ruleRow, 0);
    details.append(rules->item(ruleRow, 0)->text() + " — " +
                   rules->item(ruleRow, 1)->text());
    tables.append(snapshotTable(*inputs, "Matched Input Sections"));
    for (int inputRow = 0; inputRow < inputs->rowCount(); ++inputRow) {
      inputsView->handleInputSectionCellClick(inputRow, 0);
      details.append(inputs->item(inputRow, 0)->text() + " — " +
                     inputs->item(inputRow, 1)->text());
      tables.append(snapshotTable(*symbols, "Symbols"));
    }
  }
  return makeObject({{"tables", tables}, {"details", details}});
}

QJsonArray snapshotMemorySections(
    const std::vector<DMFX::MemoryReportData::Section> &sections) {
  QJsonArray records;
  for (const auto &section : sections)
    records.append(
        makeObject({{"id", QString::number(section.id)},
                    {"name", QString::fromStdString(section.name)},
                    {"type", QString::fromStdString(section.type)},
                    {"mapping", QString::fromStdString(section.mapping)},
                    {"vma", QString::number(section.virtualAddress)},
                    {"lma", QString::number(section.physicalAddress)},
                    {"size", QString::number(section.size)},
                    {"counted", section.consumesMemory},
                    {"address_in_region", section.addressInRegion}}));
  return records;
}

QJsonObject snapshotMemoryReport(const DMFX::MapData &data) {
  DMFX::MemoryReportData report(&data);
  QJsonArray inputs;
  for (const auto &input : data.getInputTableVector())
    inputs.append(makeObject(
        {{"archive", QString::fromStdString(data.getArchiveName(input))},
         {"file", QString::fromStdString(data.getInputFileName(input))}}));
  QJsonArray inputSections;
  for (const auto &section : data.getInputSectionVector())
    inputSections.append(
        makeObject({{"input", QString::number(section.input_file_id)},
                    {"output", QString::number(section.output_section_id)},
                    {"size", QString::number(section.section_size)},
                    {"allocated", (section.elf_section_flag & 2) != 0},
                    {"discarded", section.discarded_kind != 0}}));
  QJsonArray regions;
  for (const auto &region : report.getRegions()) {
    QJsonObject types;
    for (const auto &entry : region.sizeByType)
      types.insert(QString::fromStdString(entry.first),
                   QString::number(entry.second));
    regions.append(
        makeObject({{"name", QString::fromStdString(region.name)},
                    {"attributes", QString::fromStdString(region.attributes)},
                    {"origin", QString::number(region.origin)},
                    {"capacity", QString::number(region.length)},
                    {"used", QString::number(region.usedBytes)},
                    {"free", QString::number(region.freeBytes)},
                    {"overflow", QString::number(region.overflowBytes)},
                    {"total_overflow", region.totalOverflow},
                    {"unavailable_addresses",
                     QString::number(region.unavailableAddressCount)},
                    {"types", types},
                    {"sections", snapshotMemorySections(region.sections)}}));
  }
  return makeObject(
      {{"regions", regions},
       {"inputs", inputs},
       {"input_sections", inputSections},
       {"unmapped", snapshotMemorySections(report.getUnmappedSections())}});
}

QJsonObject snapshotDashboard(const DMFX::MapConfig &config,
                              DMFX::DMFXInfo &info, const DMFX::MapData &data) {
  QJsonObject pages;
  {
    DMFX::SummaryWindow window(&config, &info, &data);
    pages.insert(
        "index.html",
        makeObject({{"tables", snapshotTables(window, "Map Information")}}));
  }
  {
    DMFX::OutputSectionWindow window(&config, &info, &data);
    pages.insert(
        "output-sections.html",
        makeObject({{"tables", snapshotTables(window, "Output Sections")}}));
  }
  {
    DMFX::InputSectionWindow window(&config, &info, &data);
    pages.insert(
        "input-sections.html",
        makeObject({{"tables", snapshotTables(window, "Input Sections")}}));
  }
  {
    DMFX::SymbolsWindow window(&config, &info, &data);
    pages.insert("symbols.html",
                 makeObject({{"tables", snapshotTables(window, "Symbols")}}));
  }
  {
    DMFX::SegmentsWindow window(&config, &info, &data);
    pages.insert("segments.html",
                 makeObject({{"tables", snapshotTables(window, "Segments")}}));
  }
  {
    DMFX::RulesWindow window(&config, &info, &data);
    pages.insert("rules.html", snapshotRules(window));
  }
  {
    DMFX::InputAnalysisWindow window(&config, &info, &data);
    pages.insert("input-analysis.html", snapshotAnalysis(window));
  }
  QJsonArray summary;
  for (const auto &entry : data.getOutputSectionSizeTotalsByType())
    summary.append(QJsonArray{
        QString::fromStdString(data.getSectionTypeString(entry.first)),
        QString::number(entry.second)});
  QJsonArray scripts;
  for (const auto &file : data.getLinkerScriptFileVector())
    if (!file.file_path.empty())
      scripts.append(makeObject(
          {{"path", QString::fromStdString(file.file_path)},
           {"found", file.is_found},
           {"contents", QString::fromStdString(file.file_contents)}}));
  return makeObject({{"pages", pages},
                     {"summary", summary},
                     {"scripts", scripts},
                     {"memory_reports", snapshotMemoryReport(data)}});
}

} // namespace

int main(int argc, char **argv) {
  qputenv("QT_QPA_PLATFORM", "offscreen");
  QApplication application(argc, argv);
  try {
    if (argc == 2 &&
        QString::fromLocal8Bit(argv[1]) == "--check-chart-scaling") {
      using DMFX::ChartSupport;
      if (ChartSupport::getSizeFactor({}) != 1 ||
          ChartSupport::getSizeFactor({0, 0, 0}) != 1 ||
          ChartSupport::getSizeFactor({0, 1023}) != 1 ||
          ChartSupport::getSizeFactor({0, 1024}) != 1024 ||
          ChartSupport::getSizeFactor({1048576, 2097152}) != 1048576 ||
          ChartSupport::getSizeFactor({1073741824}) != 1073741824 ||
          ChartSupport::getSizeFactor({std::numeric_limits<size_t>::max()}) !=
              1073741824 ||
          ChartSupport::getUnitFromFactor(1073741824) != "GB")
        throw std::runtime_error("Chart scaling does not preserve size units");
      std::cout << "Chart scaling checks passed\n";
      return 0;
    }
    DMFX::MapConfig config;
    for (int argumentIndex = 1; argumentIndex < argc; argumentIndex += 2) {
      if (argumentIndex + 1 >= argc)
        throw std::runtime_error("Input option requires a path");
      const QString option = QString::fromLocal8Bit(argv[argumentIndex]);
      const std::string path = argv[argumentIndex + 1];
      if (option == "--map-file")
        config.setMapFileName(path);
      else if (option == "--elf")
        config.setELFFileName(path);
      else if (option == "--archive")
        config.setArchiveFileName(path);
      else
        throw std::runtime_error("Unknown input option");
    }
    DMFX::DMFXInfo info;
    DMFX::MapData data(&config);
    if (data.readBinaryMap() != 0)
      throw std::runtime_error("Cannot load reference input");
    const QJsonDocument document(snapshotDashboard(config, info, data));
    std::cout << document.toJson(QJsonDocument::Compact).toStdString() << "\n";
  } catch (const std::exception &error) {
    std::cerr << error.what() << "\n";
    return 1;
  }
  DMFX::DMFXContext::deleteDefaultContext();
  return 0;
}
