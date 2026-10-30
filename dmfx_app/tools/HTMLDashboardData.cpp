// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "HTMLDashboardData.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QSet>
#include <algorithm>
#include <array>
#include <dm/Charts/ChartSupport.h>
#include <dm/Config/MapOptions.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Core/MemoryReportData.h>
#include <dm/Support/Util.h>
#include <dm/Widgets/InputSectionsTableData.h>
#include <dm/Widgets/MapInfoTableData.h>
#include <dm/Widgets/RulesTableData.h>
#include <dm/Widgets/SegmentsTableData.h>
#include <dm/Widgets/SymbolsTableData.h>
#include <limits>
#include <map>
#include <numeric>
#include <unordered_map>

namespace DMFX {
namespace {
using Cell = HTMLDashboardData::Cell;
using Row = HTMLDashboardData::Row;
using Table = HTMLDashboardData::Table;
using Block = HTMLDashboardData::Block;

QString text(const std::string &value) { return QString::fromStdString(value); }
QString escape(const QString &value) { return value.toHtmlEscaped(); }
Cell stringCell(const QString &value, bool tooltip = true) {
  return {value, tooltip ? value : QString(), 0};
}
Cell stringCell(const std::string &value) { return stringCell(text(value)); }
Cell numberCell(uint64_t value, const MapOptions *options = nullptr) {
  const QString formatted = options && options->useLocale()
                                ? options->getLocale().toString(value)
                                : QString::number(value);
  return {formatted, formatted, value};
}
Cell hexCell(uint64_t value, const MapOptions *options = nullptr) {
  const int base = options ? options->getNumericalBaseForAddress() : 16;
  const QString formatted =
      (base == 16 ? "0x" : "") + QString::number(value, base);
  return {formatted, formatted, value};
}
Cell sizeCell(uint64_t value, Util::SizeUnit unit, const MapOptions &options) {
  return {Util::formatSize(value, unit, &options),
          Util::formatExactBytes(value, &options), value};
}
std::shared_ptr<Table> table(const QString &title, const QStringList &headers) {
  auto result = std::make_shared<Table>();
  result->title = title;
  result->headers = headers;
  return result;
}
void append(Table &target, std::initializer_list<Cell> cells) {
  target.rows.push_back({cells, QString()});
}
void sortSizes(Table &target, size_t column) {
  std::stable_sort(target.rows.begin(), target.rows.end(),
                   [column](const Row &first, const Row &second) {
                     return first.cells[column].number >
                            second.cells[column].number;
                   });
}
void formatSizes(Table &target, size_t column, const MapOptions &options,
                 const QString &label = "Size") {
  std::vector<uint64_t> sizes;
  sizes.reserve(target.rows.size());
  for (const auto &row : target.rows)
    sizes.push_back(row.cells[column].number);
  const auto unit = Util::getSizeUnit(sizes);
  target.headers[static_cast<int>(column)] = Util::getSizeHeader(label, unit);
  for (auto &row : target.rows)
    row.cells[column] = sizeCell(row.cells[column].number, unit, options);
  sortSizes(target, column);
}
QString pathsJSON(const QStringList &paths) {
  return QString::fromUtf8(QJsonDocument(QJsonArray::fromStringList(paths))
                               .toJson(QJsonDocument::Compact));
}

Cell memoryUsageCell(uint64_t bytes, uint64_t capacity,
                     const MapOptions &options) {
  const auto unit = Util::getSizeUnit({bytes});
  const QString unitName = unit == Util::SizeUnit::Bytes
                               ? QStringLiteral("B")
                               : Util::getSizeUnitName(unit);
  const double percentage =
      capacity ? 100.0 * static_cast<double>(bytes) / capacity : 0;
  return {Util::formatSize(bytes, unit, &options) + unitName + " | " +
              QString::number(percentage, 'f', 2) + '%',
          Util::formatExactBytes(bytes, &options), bytes};
}

struct Tree {
  uint64_t bytes = 0;
  std::vector<uint64_t> regionBytes;
  std::map<QString, Tree> children;
};
QString treeHTML(const Tree &tree, const QString &parent,
                 const std::vector<MemoryReportData::Region> &regions,
                 const MapOptions &options) {
  QString result;
  std::vector<const std::pair<const QString, Tree> *> children;
  children.reserve(tree.children.size());
  for (const auto &child : tree.children)
    children.push_back(&child);
  std::stable_sort(children.begin(), children.end(),
                   [](const auto *first, const auto *second) {
                     return QString::localeAwareCompare(first->first,
                                                        second->first) < 0;
                   });
  for (const auto *child : children) {
    const QString path = parent + '/' + child->first;
    const QString bytes = QString::number(child->second.bytes);
    QJsonArray usage;
    QString regionColumns;
    for (size_t index = 0; index < regions.size(); ++index) {
      const auto cell = memoryUsageCell(child->second.regionBytes[index],
                                        regions[index].length, options);
      usage.append(QJsonObject{{"name", text(regions[index].name)},
                               {"bytes", QString::number(cell.number)},
                               {"text", cell.text},
                               {"tooltip", cell.tooltip}});
      regionColumns += "<span class=\"input-tree-region\" style=\"right:" +
                       QString::number((regions.size() - index - 1) * 180) +
                       "px\" title=\"" + escape(cell.tooltip) + "\">" +
                       escape(cell.text) + "</span>";
    }
    const QString encodedUsage =
        QString::fromUtf8(QJsonDocument(usage).toJson(QJsonDocument::Compact));
    result += "<li data-name=\"" + escape(child->first) + "\" data-size=\"" +
              bytes + "\" data-path=\"" + escape(path) +
              "\" data-region-usage=\"" + escape(encodedUsage) +
              "\"><span class=\"input-tree-name\">" + escape(child->first) +
              "</span><span class=\"input-tree-size\" title=\"" + bytes +
              " Bytes\">" + bytes + "</span>" + regionColumns;
    if (!child->second.children.empty())
      result +=
          "<ul>" + treeHTML(child->second, path, regions, options) + "</ul>";
    result += "</li>";
  }
  return result;
}

std::shared_ptr<Table>
memorySections(const std::vector<MemoryReportData::Section> &sections,
               const QString &title) {
  auto result = table(title, {"Output Section", "Section Type", "Mapping",
                              "VMA", "LMA", "Size (Bytes)", "Counted (Bytes)"});
  for (const auto &section : sections) {
    QStringList values{
        text(section.name),
        text(section.type),
        text(section.mapping),
        "0x" + QString::number(section.virtualAddress, 16),
        "0x" + QString::number(section.physicalAddress, 16),
        QString::number(section.size),
        QString::number(section.consumesMemory ? section.size : 0)};
    Row row;
    for (const auto &value : values)
      row.cells.push_back(stringCell(value, false));
    row.cells[5].number = section.size;
    result->rows.push_back(std::move(row));
  }
  return result;
}
} // namespace

HTMLDashboardData::HTMLDashboardData(const MapConfig &config, DMFXInfo &info,
                                     const MapData &data) {
  MapOptions options;
  Pages = {{"index.html", "Summary", {}},
           {"output-sections.html", "Output Sections", {}},
           {"rules.html", "Rules", {}},
           {"input-sections.html", "Input Sections", {}},
           {"symbols.html", "Symbols", {}},
           {"segments.html", "Segments", {}},
           {"input-analysis.html", "Input Analysis", {}},
           {"search.html", "Search", {}},
           {"linker-scripts.html", "Linker Scripts", {}},
           {"memory-reports.html", "Memory Reports", {}}};
  const auto &outputs = data.getOutputSectionVector();
  const auto &inputs = data.getInputTableVector();
  const auto &analysisInputs = data.getInputAnalysisInputSectionVector();
  const auto &analysisSymbols = data.getInputAnalysisResolvedSymbolVector();
  const auto &analysisOutputs = data.getInputAnalysisOutputSectionVector();
  const auto &paddings = data.getOutputSectionPaddingVector();
  // One-pass indexes replace per-output padding scans and per-row path
  // rebuilding.
  std::unordered_map<uint64_t, uint64_t> paddingSizes;
  for (const auto &padding : paddings)
    if (padding.end_offset >= padding.start_offset)
      paddingSizes[padding.output_section_id] +=
          padding.end_offset - padding.start_offset;

  MapInfoTableData mapInfo(&data);
  auto information = table("Map Information", {"Field", "Value"});
  for (const auto &row : mapInfo.getRows())
    append(*information, {stringCell(row.field), stringCell(row.value)});
  Pages[0].blocks.push_back({QString(), information, QString()});
  const auto totals = data.getOutputSectionSizeTotalsByType();
  const uint64_t totalSize = std::accumulate(
      totals.begin(), totals.end(), uint64_t{0},
      [](uint64_t sum, const auto &entry) { return sum + entry.second; });
  QString legend =
      "<table id=\"summary-sizes\"><thead><tr><th>Section Type</th><th>Size "
      "(Bytes)</th><th>Share</th></tr></thead><tbody>";
  for (const auto &entry : totals) {
    const QString name = text(data.getSectionTypeString(entry.first));
    const QString color = QString::fromLatin1(
        ChartSupport::getSummarySectionColor(name.toStdString()));
    double share = 0.0;
    if (totalSize != 0)
      share = 100.0 * entry.second / totalSize;
    legend += "<tr><td><label class=\"summary-slice-control\"><input "
              "type=\"checkbox\" aria-label=\"Show " +
              escape(name) + " slice\"" +
              (entry.first == MapData::Debug ? QString() : " checked") +
              "><span class=\"swatch\" style=\"background:" + color +
              "\"></span>" + escape(name) + "</label></td><td>" +
              QString::number(entry.second) + "</td><td>" +
              QString::number(share, 'f', 2) + "%</td></tr>";
  }
  const QString summary =
      "<section><h2>Size Summary</h2><p>Total: " + QString::number(totalSize) +
      " Bytes</p><div class=\"size-summary\"><div "
      "class=\"summary-chart\"><canvas id=\"summary-chart\" width=\"220\" "
      "height=\"220\" "
      "role=\"img\" aria-label=\"Section size breakdown\" "
      "aria-describedby=\"summary-sizes\" hidden>"
      "Section sizes are listed in the adjacent table.</canvas><p "
      "id=\"summary-chart-status\" role=\"status\">"
      "Enable JavaScript to display the chart.</p></div><div "
      "class=\"table-scroll\">" +
      legend + "</tbody></table></div></div></section>";
  Pages[0].blocks.insert(Pages[0].blocks.begin(),
                         {summary, nullptr, QString()});

  std::vector<uint64_t> outputSizes;
  for (size_t index = 0; index < outputs.size(); ++index) {
    const auto *output = outputs[index];
    if (!output || !output->output_section_size ||
        info.getExcludeList().count(index))
      continue;
    outputSizes.insert(
        outputSizes.end(),
        {output->output_section_size, paddingSizes[index], output->entry_size});
  }
  const auto outputUnit = Util::getSizeUnit(outputSizes);
  auto outputTable = table(
      "Output Sections",
      {" Output Section", Util::getSizeHeader("Size", outputUnit),
       Util::getSizeHeader("Padding", outputUnit), "ELF Type", "Offset", "VMA",
       "LMA", "Alignment", Util::getSizeHeader("Entry Size", outputUnit),
       "Flags", "Segments"});
  uint64_t excluded = 0;
  for (size_t index = 0; index < outputs.size(); ++index) {
    const auto *output = outputs[index];
    if (!output || !output->output_section_size)
      continue;
    if (info.getExcludeList().count(index)) {
      ++excluded;
      continue;
    }
    const std::string elfType =
        data.getELFTypeString(output->output_section_type);
    QString segments;
    for (const auto id : output->segment_id) {
      QString name = text(data.getSegmentNameFromID(id));
      if (name.isEmpty())
        name = "Segment " + QString::number(id + 1);
      if (!segments.isEmpty())
        segments += ',';
      segments += name;
    }
    append(*outputTable,
           {stringCell(data.getOutputSectionName(*output)),
            sizeCell(output->output_section_size, outputUnit, options),
            sizeCell(paddingSizes[index], outputUnit, options),
            stringCell(elfType.size() >= 4 ? elfType.substr(4) : std::string()),
            hexCell(output->output_section_offset, &options),
            hexCell(output->output_section_permissions & 2
                        ? output->virtual_address
                        : 0,
                    &options),
            hexCell(output->physical_address, &options),
            hexCell(output->output_section_alignment, &options),
            sizeCell(output->entry_size, outputUnit, options),
            stringCell(data.getFlagString(output->output_section_permissions)),
            stringCell(segments)});
  }
  sortSizes(*outputTable, 1);
  if (excluded) {
    Row row;
    row.cells.resize(outputTable->headers.size());
    row.cells[0] = stringCell(QString::number(excluded) +
                              " Output Sections have been removed by user");
    outputTable->rows.push_back(std::move(row));
  }
  Pages[1].blocks.push_back({QString(), outputTable, QString()});
  InputSectionsTableData inputData(&config, &info, &data);
  inputData.prepareInputSectionsData();
  auto inputTable = table("Input Sections",
                          {"Input Section", "Size (Bytes)", "VMA", "LMA",
                           "Type", "Flags", "Output Section",
                           "Origin Input Object File", "Origin Archive File"});
  for (const auto &row : inputData.getRows())
    append(*inputTable,
           {stringCell(row.inputSection), numberCell(row.size),
            hexCell(row.virtualAddress, &options),
            hexCell(row.physicalAddress, &options), stringCell(row.type),
            stringCell(row.flags), stringCell(row.outputSection),
            stringCell(row.inputFile), stringCell(row.archive)});
  formatSizes(*inputTable, 1, options);
  Pages[3].blocks.push_back({QString(), inputTable, QString()});

  SymbolsTableData symbolData(&config, &info, &data);
  symbolData.prepareSymbolsData();
  auto symbolTable = table(
      "Symbols", {"Symbol", "Size (Bytes)", "Value", "Type", "Binding",
                  "Output Section", "Input Section", "Input File", "Archive"});
  for (const auto &row : symbolData.getRows())
    append(*symbolTable,
           {stringCell(row.name), numberCell(row.size),
            hexCell(row.value, &options), stringCell(row.type),
            stringCell(row.binding), stringCell(row.outputSection),
            stringCell(row.inputSection), stringCell(row.inputFile),
            stringCell(row.archive)});
  formatSizes(*symbolTable, 1, options);
  Pages[4].blocks.push_back({QString(), symbolTable, QString()});

  SegmentsTableData segmentData(&config, &info, &data);
  segmentData.prepareSegmentsData();
  std::vector<uint64_t> segmentSizes;
  for (const auto &row : segmentData.getRows()) {
    segmentSizes.push_back(row.fileSize);
    segmentSizes.push_back(row.memorySize);
  }
  const auto segmentUnit = Util::getSizeUnit(segmentSizes);
  auto segmentTable = table(
      "Segments", {"Segment", "Type", "Permissions", "VMA", "LMA", "Offset",
                   Util::getSizeHeader("File Size", segmentUnit),
                   Util::getSizeHeader("Memory Size", segmentUnit), "Alignment",
                   "Output Sections"});
  for (const auto &row : segmentData.getRows())
    append(*segmentTable,
           {stringCell(row.name), stringCell(row.type),
            stringCell(row.permissions), hexCell(row.virtualAddress, &options),
            hexCell(row.physicalAddress, &options),
            hexCell(row.offset, &options),
            sizeCell(row.fileSize, segmentUnit, options),
            sizeCell(row.memorySize, segmentUnit, options),
            hexCell(row.alignment, &options), stringCell(row.outputSections)});
  sortSizes(*segmentTable, 7);
  Pages[5].blocks.push_back({QString(), segmentTable, QString()});
  for (const auto index : {1, 3, 4, 5})
    Pages[7].blocks.insert(Pages[7].blocks.end(), Pages[index].blocks.begin(),
                           Pages[index].blocks.end());

  RulesTableData ruleData(data);
  auto ruleTable =
      table("Rules", {"Output Section", "Rule", "Matched Sections"});
  for (const auto &rule : ruleData.getRows())
    append(*ruleTable,
           {stringCell(rule.outputSection),
            {rule.rule, rule.tooltip, 0},
            {numberCell(rule.matchedSections, &options).text,
             QString::number(rule.matchedSections), rule.matchedSections}});
  Pages[2].blocks.push_back(
      {QString(), ruleTable,
       "<h2>Rule Drilldown</h2><p>Expand a rule to see its matched input "
       "sections and their symbols.</p>"});
  const auto &rawInputs = data.getInputSectionVector();
  const auto &rawSymbols = data.getResolvedSymbolVector();
  for (const auto &rule : ruleData.getRows()) {
    auto matched = table("Matched Input Sections",
                         {"Input Section", "Input File", "Size (Bytes)"});
    for (const auto id : data.getInputSectionIDsForRule(rule.id)) {
      const auto &section = rawInputs[id];
      append(*matched,
             {stringCell(data.getInputSectionNameFromID(id)),
              stringCell(data.getInputFileNameFromID(section.input_file_id)),
              numberCell(section.section_size)});
      matched->rows.back().cells[0].number = id;
    }
    formatSizes(*matched, 2, options);
    Pages[2].blocks.push_back({"<details><summary>" +
                                   escape(rule.outputSection) + " — " +
                                   escape(rule.rule) + "</summary>",
                               matched, QString()});
    for (const auto &input : matched->rows) {
      auto symbols = table(
          "Symbols", {"Symbol", "Size (Bytes)", "Value", "Type", "Binding"});
      for (const auto id :
           data.getSymbolIDsForInputSection(input.cells[0].number)) {
        const auto &symbol = rawSymbols[id];
        append(*symbols,
               {stringCell(data.getSymbolName(symbol)),
                numberCell(symbol.symbol_size), hexCell(symbol.symbol_value),
                stringCell(data.getSymbolTypeString(symbol)),
                stringCell(data.getSymbolBindingString(symbol))});
      }
      formatSizes(*symbols, 1, options);
      Pages[2].blocks.push_back({"<details><summary>" +
                                     escape(input.cells[0].text) + " — " +
                                     escape(input.cells[1].text) + "</summary>",
                                 symbols, "</details>"});
    }
    Pages[2].blocks.push_back({"</details>", nullptr, QString()});
  }

  MemoryReportData report(&data);
  std::vector<QString> inputPaths;
  inputPaths.reserve(inputs.size());
  Tree tree;
  for (size_t inputIndex = 0; inputIndex < inputs.size(); ++inputIndex) {
    const auto &input = inputs[inputIndex];
    const QString path = Util::normalizedInputPath(
        text(data.getArchiveName(input)), text(data.getInputFileName(input)));
    inputPaths.push_back(path);
    Tree *parent = &tree;
    for (const auto &part : path.split('/', Qt::SkipEmptyParts)) {
      parent = &parent->children[part];
      parent->bytes += input.input_file_size;
      parent->regionBytes.resize(report.getRegions().size(), 0);
      for (size_t regionIndex = 0; regionIndex < report.getRegions().size();
           ++regionIndex) {
        const auto &region = report.getRegions()[regionIndex];
        const auto found = region.sizeByInput.find(inputIndex);
        if (found != region.sizeByInput.end()) {
          auto &total = parent->regionBytes[regionIndex];
          total += std::min(found->second,
                            std::numeric_limits<uint64_t>::max() - total);
        }
      }
    }
  }
  auto pathForInput = [&](uint64_t id) {
    return id < inputPaths.size() ? inputPaths[id] : QString();
  };
  QMap<QString, QStringList> pathsByOutput;
  QMap<QString, QSet<QString>> seenPaths;
  std::unordered_map<uint64_t, uint64_t> inputCounts, symbolCounts,
      sectionCounts;
  for (const auto &section : analysisInputs) {
    ++inputCounts[section.input_file_id];
    ++sectionCounts[section.output_section_id];
    const auto *output = data.getOutputSectionFromID(section.output_section_id);
    const QString path = pathForInput(section.input_file_id);
    if (!output || path.isEmpty())
      continue;
    const QString name = text(data.getOutputSectionName(*output));
    if (!seenPaths[name].contains(path)) {
      seenPaths[name].insert(path);
      pathsByOutput[name].append(path);
    }
  }
  for (const auto &symbol : analysisSymbols)
    ++symbolCounts[symbol.input_file_id];
  auto archives =
      table("Archive Inputs",
            {"Archive", "Input File", "Size (Bytes)", "Sections", "Symbols"});
  auto objects = table("Object File Inputs", archives->headers);
  for (const auto &region : report.getRegions()) {
    archives->headers.append(text(region.name));
    objects->headers.append(text(region.name));
  }
  for (size_t index = 0; index < inputs.size(); ++index) {
    const auto &input = inputs[index];
    if (!input.archive_file_entry_id && data.getInputFileName(input).empty())
      continue;
    auto &target = input.archive_file_entry_id ? *archives : *objects;
    append(target,
           {stringCell(data.getArchiveName(input)),
            stringCell(data.getInputFileName(input)),
            numberCell(input.input_file_size), numberCell(inputCounts[index]),
            numberCell(symbolCounts[index])});
    for (const auto &region : report.getRegions()) {
      const auto found = region.sizeByInput.find(index);
      const uint64_t bytes =
          found == region.sizeByInput.end() ? 0 : found->second;
      target.rows.back().cells.push_back(
          memoryUsageCell(bytes, region.length, options));
    }
    target.rows.back().inputPaths =
        pathsJSON(inputPaths[index].isEmpty() ? QStringList()
                                              : QStringList{inputPaths[index]});
  }
  formatSizes(*archives, 2, options);
  formatSizes(*objects, 2, options);
  auto analysisInputTable =
      table("Input Sections",
            {"Input Section", "Input File", "Archive", "Output Section",
             "Size (Bytes)", "VMA", "LMA", "Type", "Flags"});
  for (const auto &section : analysisInputs) {
    append(
        *analysisInputTable,
        {stringCell(data.getStringFromId(section.input_section_id)),
         stringCell(data.getInputFileNameFromID(section.input_file_id)),
         stringCell(data.getArchiveNameFromInputFileID(section.input_file_id)),
         stringCell(data.getOutputSectionNameFromID(section.output_section_id)),
         numberCell(section.section_size), hexCell(section.virtual_address),
         hexCell(section.physical_address),
         stringCell(data.getELFTypeString(section.elf_section_type)),
         stringCell(data.getFlagString(section.elf_section_flag))});
    const QString path = pathForInput(section.input_file_id);
    analysisInputTable->rows.back().inputPaths =
        pathsJSON(path.isEmpty() ? QStringList() : QStringList{path});
  }
  formatSizes(*analysisInputTable, 4, options);
  auto analysisOutputTable =
      table("Output Sections", {"Output Section", "Size (Bytes)", "VMA", "LMA",
                                "Type", "Flags", "Input Sections"});
  std::array<uint64_t, 7> analysisTotals{};
  for (const auto *output : analysisOutputs) {
    if (!output)
      continue;
    const uint64_t id = output - data.getMapFile().outputSections.data();
    append(*analysisOutputTable,
           {stringCell(data.getOutputSectionName(*output)),
            numberCell(output->output_section_size + paddingSizes[id]),
            hexCell(output->virtual_address), hexCell(output->physical_address),
            stringCell(data.getELFTypeString(output->output_section_type)),
            stringCell(data.getFlagString(output->output_section_permissions)),
            numberCell(sectionCounts[id])});
    analysisOutputTable->rows.back().inputPaths = pathsJSON(
        pathsByOutput.value(text(data.getOutputSectionName(*output))));
    const auto type = data.getSectionType(*output);
    if (type != MapData::Debug && type != MapData::Ignore)
      analysisTotals[type] += output->output_section_size;
  }
  formatSizes(*analysisOutputTable, 1, options);
  auto analysisSymbolTable =
      table("Symbols", {"Symbol", "Type", "Size (Bytes)", "Value", "Input File",
                        "Archive", "Input Section", "Output Section"});
  for (const auto &symbol : analysisSymbols) {
    const auto *section = data.getInputSectionFromID(symbol.input_section_id);
    append(
        *analysisSymbolTable,
        {stringCell(data.getSymbolName(symbol)),
         stringCell(data.getSymbolTypeString(symbol)),
         numberCell(symbol.symbol_size), hexCell(symbol.symbol_value),
         stringCell(data.getInputFileNameFromID(symbol.input_file_id)),
         stringCell(data.getArchiveNameFromInputFileID(symbol.input_file_id)),
         stringCell(section
                        ? text(data.getStringFromId(section->input_section_id))
                        : QString()),
         stringCell(section ? text(data.getOutputSectionNameFromID(
                                  section->output_section_id))
                            : QString())});
    const QString path = pathForInput(symbol.input_file_id);
    analysisSymbolTable->rows.back().inputPaths =
        pathsJSON(path.isEmpty() ? QStringList() : QStringList{path});
  }
  formatSizes(*analysisSymbolTable, 2, options);
  QString treeMarkup =
      "<section class=\"input-tree-section\" "
      "style=\"--input-tree-region-count:" +
      QString::number(report.getRegions().size()) +
      "\"><h2>All Inputs</h2><div "
      "class=\"input-tree-controls\" hidden>"
      "<button type=\"button\" data-tree-action=\"expand\">Expand "
      "all</button><button type=\"button\" "
      "data-tree-action=\"collapse\">Collapse all</button>"
      "</div><p class=\"input-tree-status\" role=\"status\">Enable JavaScript "
      "to expand and collapse input files.</p>"
      "<div class=\"input-tree-scroll\"><div "
      "class=\"input-tree-columns\"><span>Input Files</span><span>Size "
      "(Bytes)</span>";
  for (const auto &region : report.getRegions())
    treeMarkup += "<span>" + escape(text(region.name) + " Usage") + "</span>";
  treeMarkup +=
      "</div><div class=\"input-tree-widget\"><ul class=\"input-tree\">" +
      treeHTML(tree, QString(), report.getRegions(), options) +
      "</ul></div></div></section>"
      "<section id=\"input-drilldown\" tabindex=\"-1\"><h2>Input "
      "Details</h2><p id=\"input-drilldown-status\" role=\"status\">"
      "Select an input above to inspect its sections and symbols.</p><button "
      "id=\"clear-input-selection\" type=\"button\" hidden>Show all "
      "inputs</button></section>";
  Pages[6].blocks.push_back({treeMarkup, nullptr, QString()});
  if (report.hasData())
    Pages[6].blocks.push_back(
        {"<p>Memory-region columns show each input's allocated section bytes "
         "and percentage of region capacity. Runtime and load images follow "
         "Memory Reports mappings; linker padding is not attributed to inputs. "
         "Zero-capacity regions show 0.00%.</p>",
         nullptr, QString()});
  for (auto &target : {archives, objects, analysisSymbolTable,
                       analysisInputTable, analysisOutputTable}) {
    target->hideWhenEmpty = target == archives || target == objects;
    if (target->hideWhenEmpty && target->rows.empty())
      continue;
    target->inputPaths = true;
    target->drilldown = target == analysisInputTable ||
                        target == analysisOutputTable ||
                        target == analysisSymbolTable;
    Pages[6].blocks.push_back({QString(), target, QString()});
  }
  std::unordered_map<std::string, uint64_t> factorTotals;
  for (const auto &entry : data.getOutputSectionSizeTotalsByType())
    if (entry.first != MapData::Ignore)
      factorTotals[data.getSectionTypeString(entry.first)] = entry.second;
  const int factor =
      ChartSupport::getSizeFactor(ChartSupport::getValuesFromMap(factorTotals));
  auto chart = table("Section Summary", {"Section Type", "Size (Bytes)"});
  for (size_t index = 0; index < analysisTotals.size(); ++index) {
    if (!analysisTotals[index])
      continue;
    const QString label =
        text(data.getSectionTypeString(
            static_cast<MapData::SectionType>(index))) +
        ':' +
        QString::number(static_cast<double>(analysisTotals[index]) / factor,
                        'f', options.getPrecision());
    // Match QPieSeries' qreal display; the detailed tables retain exact bytes.
    append(*chart,
           {stringCell(label, false),
            stringCell(QString::number(
                           static_cast<double>(analysisTotals[index]), 'f', 0),
                       false)});
  }
  Pages[6].blocks.push_back({QString(), chart, QString()});

  for (const auto &file : data.getLinkerScriptFileVector()) {
    if (file.file_path.empty())
      continue;
    const QString markup =
        "<details><summary>" + escape(text(file.file_path)) + "</summary>" +
        (file.is_found ? "<pre>" + escape(text(file.file_contents)) + "</pre>"
                       : "<p>Linker script contents unavailable.</p>") +
        "</details>";
    Pages[8].blocks.push_back({markup, nullptr, QString()});
  }
  if (Pages[8].blocks.empty())
    Pages[8].blocks.push_back(
        {"<p>No linker script records available.</p>", nullptr, QString()});

  auto memorySummary = table(
      "Memory Regions", {"Memory Region", "Attributes", "Origin",
                         "Capacity (Bytes)", "Used (Bytes)", "Free (Bytes)",
                         "Used (%)", "Overflow (Bytes)", "Mapped Sections"});
  QString memoryIntro = "<p>Usage is the sum of allocated output-section sizes "
                        "assigned to each region. "
                        "Free space is capacity minus those sizes.</p>";
  if (!report.hasData())
    memoryIntro += "<p>No memory regions are recorded in this input.</p>";
  Pages[9].blocks.push_back({memoryIntro, memorySummary, QString()});
  for (const auto &region : report.getRegions()) {
    const QString name = text(region.name);
    const double percentage =
        region.length
            ? 100.0 * static_cast<double>(region.usedBytes) / region.length
            : 0;
    const QStringList values{name,
                             text(region.attributes),
                             "0x" + QString::number(region.origin, 16),
                             QString::number(region.length),
                             QString::number(region.usedBytes),
                             QString::number(region.freeBytes),
                             QString::number(percentage, 'f', 2),
                             QString::number(region.overflowBytes),
                             QString::number(region.sections.size())};
    Row row;
    for (const auto &value : values)
      row.cells.push_back(stringCell(value, false));
    memorySummary->rows.push_back(std::move(row));
    QString details = "<details open><summary>" + escape(name) + " — " +
                      QString::number(region.usedBytes) + " / " +
                      QString::number(region.length) + " Bytes used</summary>";
    if (region.unavailableAddressCount)
      details += "<p class=\"memory-warning\">" +
                 QString::number(region.unavailableAddressCount) +
                 " allocated section mappings have unavailable or "
                 "out-of-region addresses. Usage uses the recorded "
                 "region IDs and section sizes; an address-layout or overlap "
                 "calculation is not available.</p>";
    if (region.overflowBytes || region.totalOverflow)
      details +=
          "<p class=\"memory-warning\">Region capacity exceeded" +
          (region.totalOverflow
               ? QString("; section totals exceed the 64-bit range.")
               : " by " + QString::number(region.overflowBytes) + " Bytes.") +
          "</p>";
    const QString width = QString::number(std::min(100.0, percentage), 'f', 2);
    details += "<div class=\"memory-usage-bar\" role=\"meter\" aria-label=\"" +
               escape(name + " usage") +
               "\" aria-valuemin=\"0\" aria-valuemax=\"100\" aria-valuenow=\"" +
               width + "\"><span style=\"width:" + width + "%\"></span></div>";
    auto breakdown =
        table(name + " Usage by Type",
              {"Section Type", "Used (Bytes)", "Share of Used (%)"});
    for (const QString &type : QStringList{"Code", "Data", "BSS", "Read Only",
                                           "Debug", "No Alloc", "Ignore"}) {
      const auto found = region.sizeByType.find(type.toStdString());
      const uint64_t size =
          found == region.sizeByType.end() ? 0 : found->second;
      const double share =
          region.usedBytes
              ? 100.0 * static_cast<double>(size) / region.usedBytes
              : 0;
      append(*breakdown,
             {stringCell(type, false), stringCell(QString::number(size), false),
              stringCell(QString::number(share, 'f', 2), false)});
    }
    Pages[9].blocks.push_back({details, breakdown, QString()});
    auto sections = memorySections(region.sections, name + " Output Sections");
    sections->headers[6] = name + " Size (Bytes)";
    sortSizes(*sections, 5);
    Pages[9].blocks.push_back({QString(), sections, "</details>"});
  }
  if (!report.getUnmappedSections().empty())
    Pages[9].blocks.push_back(
        {"<p class=\"memory-warning\">Some allocated output sections could not "
         "be assigned "
         "to a memory region and are excluded from region usage. Missing "
         "region IDs are inferred only when "
         "the entire section fits exactly one region.</p>",
         memorySections(report.getUnmappedSections(),
                        "Unmapped Output Sections"),
         QString()});
}

std::vector<HTMLDashboardData::Page> HTMLDashboardData::takePages() {
  return std::move(Pages);
}
} // namespace DMFX
