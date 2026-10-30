#include <QApplication>
#include <QByteArray>
#include <QStatusBar>
#include <QTableWidgetItem>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/SymbolsWindow.h>
#include <dm/Widgets/MapTableWidgetItem.h>
#include <dm/Widgets/OutputSectionTableView.h>
#include <dm/Widgets/SymbolsTableView.h>

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {
int Failures = 0;

struct SymbolRow {
  uint64_t id = 0;
  std::string name;
  uint64_t size = 0;
  uint64_t value = 0;
  std::string type;
  std::string outputSectionName;
  std::string inputSectionName;
  std::string inputFileName;
  std::string archiveName;
};

void expectTrue(bool condition, const std::string &what) {
  if (condition)
    return;
  std::cerr << "FAIL: " << what << "\n";
  ++Failures;
}

void expectEqual(uint64_t actual, uint64_t expected, const std::string &what) {
  if (actual == expected)
    return;
  std::cerr << "FAIL: " << what << " expected " << expected << " got " << actual
            << "\n";
  ++Failures;
}

void expectEqual(const std::string &actual, const std::string &expected,
                 const std::string &what) {
  if (actual == expected)
    return;
  std::cerr << "FAIL: " << what << " expected " << expected << " got " << actual
            << "\n";
  ++Failures;
}

uint64_t parseSizeValue(const QTableWidgetItem *item) {
  if (!item)
    return std::numeric_limits<uint64_t>::max();

  QString text = item->toolTip();
  text.remove(QStringLiteral(" Bytes"));
  text.remove(QLatin1Char(','));
  bool ok = false;
  const uint64_t value = text.toULongLong(&ok);
  if (!ok)
    return std::numeric_limits<uint64_t>::max();
  return value;
}

bool isSizeHeader(const QString &text, const QString &label) {
  return QStringList{label + " (Bytes)", label + " (KB)", label + " (MB)",
                     label + " (GB)", label + " (TB)"}
      .contains(text);
}

uint64_t parseAddressValue(const QTableWidgetItem *item) {
  if (!item)
    return std::numeric_limits<uint64_t>::max();

  bool ok = false;
  const uint64_t value = item->text().toULongLong(&ok, 0);
  if (!ok)
    return std::numeric_limits<uint64_t>::max();
  return value;
}

std::string getExpectedSegmentNames(const DMFX::MapData &mapData,
                                    const DMFX::OutputSection &section) {
  std::string segmentNames;
  for (auto segmentID : section.segment_id) {
    const std::string segmentName = mapData.getSegmentNameFromID(segmentID);
    if (segmentName.empty())
      continue;
    if (!segmentNames.empty())
      segmentNames += ",";
    segmentNames += segmentName;
  }
  return segmentNames;
}

std::vector<SymbolRow> buildExpectedSymbolsForSection(
    const DMFX::MapData &mapData,
    DMFX::MapDataTypes::OutputSectionIDType outputSectionID) {
  std::vector<SymbolRow> rows;

  const auto &symbols = mapData.getResolvedSymbolVector();
  for (size_t index = 0; index < symbols.size(); ++index) {
    const auto &symbol = symbols[index];
    const std::string symbolName = mapData.getSymbolName(symbol);
    if (symbolName.empty())
      continue;

    const auto *inputSection = mapData.getInputSectionFromID(
        static_cast<DMFX::MapDataTypes::InputSectionIDType>(
            symbol.input_section_id));
    if (!inputSection || inputSection->output_section_id != outputSectionID)
      continue;

    SymbolRow row;
    row.id = static_cast<uint64_t>(index);
    row.name = symbolName;
    row.size = symbol.symbol_size;
    row.value = symbol.symbol_value;
    row.type = mapData.getSymbolTypeString(symbol);
    row.outputSectionName = mapData.getOutputSectionNameFromID(outputSectionID);
    row.inputSectionName = mapData.getInputSectionNameFromID(
        static_cast<DMFX::MapDataTypes::InputSectionIDType>(
            symbol.input_section_id));
    row.inputFileName = mapData.getInputFileNameFromID(
        static_cast<DMFX::MapDataTypes::InputTableIDType>(
            symbol.input_file_id));
    row.archiveName = mapData.getArchiveNameFromInputFileID(
        static_cast<DMFX::MapDataTypes::InputTableIDType>(
            symbol.input_file_id));
    rows.push_back(std::move(row));
  }

  std::stable_sort(rows.begin(), rows.end(),
                   [](const SymbolRow &lhs, const SymbolRow &rhs) {
                     if (lhs.size != rhs.size)
                       return lhs.size > rhs.size;
                     if (lhs.name != rhs.name)
                       return lhs.name < rhs.name;
                     return lhs.id < rhs.id;
                   });
  return rows;
}

} // namespace

int main(int argc, char **argv) {
  if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
  QApplication app(argc, argv);

  if (argc != 2) {
    std::cerr << "usage: " << argv[0] << " <map-file>\n";
    return 2;
  }

  DMFX::MapConfig config;
  config.setMapFileName(argv[1]);
  DMFX::MapData mapData(&config);
  expectEqual(static_cast<uint64_t>(mapData.readBinaryMap()), 0,
              "readBinaryMap");

  DMFX::DMFXInfo dInfo;
  DMFX::OutputSectionWindow outputSectionWindow(&config, &dInfo, &mapData,
                                                nullptr);
  expectTrue(outputSectionWindow.validateWindow(),
             "validate output section view");

  auto *outputSectionTable =
      outputSectionWindow.findChild<DMFX::OutputSectionTableView *>(
          QStringLiteral("OutputSectionTableView"));
  expectTrue(outputSectionTable != nullptr, "find output section table");
  if (!outputSectionTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  constexpr int segmentsColumn = 10;
  expectEqual(static_cast<uint64_t>(outputSectionTable->columnCount()), 11,
              "output sections column count");
  expectTrue(
      isSizeHeader(outputSectionTable->horizontalHeaderItem(1)->text(), "Size"),
      "output sections size header");
  expectTrue(isSizeHeader(outputSectionTable->horizontalHeaderItem(2)->text(),
                          "Padding"),
             "output sections padding header");
  expectTrue(isSizeHeader(outputSectionTable->horizontalHeaderItem(8)->text(),
                          "Entry Size"),
             "output sections entry size header");
  const auto *segmentsHeader =
      outputSectionTable->horizontalHeaderItem(segmentsColumn);
  expectEqual(segmentsHeader ? segmentsHeader->text().toStdString() : "",
              "Segments", "output sections segments header");

  size_t segmentMappingCount = 0;
  for (int row = 0; row < outputSectionTable->rowCount(); ++row) {
    auto *sectionItem = dynamic_cast<DMFX::MapTableWidgetItem *>(
        outputSectionTable->item(row, 0));
    if (!sectionItem ||
        sectionItem->text().contains("have been removed by user"))
      continue;

    const auto *section = mapData.getOutputSectionFromID(
        static_cast<DMFX::MapDataTypes::OutputSectionIDType>(
            sectionItem->getTableDataID()));
    expectTrue(section != nullptr, "output section data for segment mapping");
    if (!section)
      continue;

    const std::string expectedSegments =
        getExpectedSegmentNames(mapData, *section);
    const std::string actualSegments =
        outputSectionTable->item(row, segmentsColumn)
            ? outputSectionTable->item(row, segmentsColumn)
                  ->text()
                  .toStdString()
            : std::string();
    expectEqual(actualSegments, expectedSegments,
                "output section segment mapping");
    if (!expectedSegments.empty()) {
      ++segmentMappingCount;
      std::cout << "Output section segments: "
                << sectionItem->text().toStdString() << "=" << actualSegments
                << "\n";
    }
  }
  std::cout << "Output section segment mappings: " << segmentMappingCount
            << "\n";

  int selectedRow = -1;
  DMFX::MapDataTypes::OutputSectionIDType selectedOutputSectionID = 0;
  std::string selectedOutputSectionName;
  std::vector<SymbolRow> expectedRows;
  for (int row = 0; row < outputSectionTable->rowCount(); ++row) {
    auto *sectionItem = dynamic_cast<DMFX::MapTableWidgetItem *>(
        outputSectionTable->item(row, 0));
    if (!sectionItem)
      continue;
    if (sectionItem->text().contains("have been removed by user"))
      continue;

    const auto outputSectionID =
        static_cast<DMFX::MapDataTypes::OutputSectionIDType>(
            sectionItem->getTableDataID());
    auto rowsForSection =
        buildExpectedSymbolsForSection(mapData, outputSectionID);
    if (rowsForSection.empty())
      continue;
    if (rowsForSection.size() <= expectedRows.size())
      continue;

    selectedRow = row;
    selectedOutputSectionID = outputSectionID;
    selectedOutputSectionName =
        mapData.getOutputSectionNameFromID(selectedOutputSectionID);
    expectedRows = std::move(rowsForSection);
  }

  expectTrue(selectedRow >= 0, "find output section row with symbols");
  expectTrue(!selectedOutputSectionName.empty(),
             "selected output section name");
  expectTrue(!expectedRows.empty(), "expected symbol rows non-empty");
  if (selectedRow < 0 || selectedOutputSectionName.empty() ||
      expectedRows.empty()) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  outputSectionTable->handleOutputSectionCellClick(selectedRow, 0);
  app.processEvents();

  DMFX::SymbolsWindow *symbolsWindow =
      outputSectionWindow.getSymbolsWindowForTesting();
  expectTrue(symbolsWindow != nullptr, "section click opens Symbols window");
  if (!symbolsWindow) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  DMFX::SymbolsTableView *symbolsTable = symbolsWindow->getSymbolsTableView();
  expectTrue(symbolsTable != nullptr, "symbols table exists");
  if (!symbolsTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  expectTrue(symbolsWindow->statusBar()->currentMessage() ==
                 QStringLiteral("Idle"),
             "symbols window leaves waiting state after section click");

  size_t visibleCount = 0;
  for (int row = 0; row < symbolsTable->rowCount(); ++row)
    visibleCount += symbolsTable->isRowHidden(row) ? 0 : 1;

  expectEqual(visibleCount, expectedRows.size(), "filtered symbol row count");
  std::cout << "Clicked output section: " << selectedOutputSectionName << "\n";
  std::cout << "Filtered symbol count: " << visibleCount << "\n";

  size_t expectedIndex = 0;
  for (int row = 0; row < symbolsTable->rowCount(); ++row) {
    if (symbolsTable->isRowHidden(row))
      continue;

    expectTrue(expectedIndex < expectedRows.size(),
               "visible row index in expected range");
    if (expectedIndex >= expectedRows.size())
      break;

    const SymbolRow &expected = expectedRows[expectedIndex];
    const std::string actualName =
        symbolsTable->item(row, 0)
            ? symbolsTable->item(row, 0)->text().toStdString()
            : std::string();
    const uint64_t actualSize = parseSizeValue(symbolsTable->item(row, 1));
    const uint64_t actualValue = parseAddressValue(symbolsTable->item(row, 2));
    const std::string actualType =
        symbolsTable->item(row, 3)
            ? symbolsTable->item(row, 3)->text().toStdString()
            : std::string();
    const std::string actualOutputSection =
        symbolsTable->item(row, 5)
            ? symbolsTable->item(row, 5)->text().toStdString()
            : std::string();
    const std::string actualInputSection =
        symbolsTable->item(row, 6)
            ? symbolsTable->item(row, 6)->text().toStdString()
            : std::string();
    const std::string actualInputFile =
        symbolsTable->item(row, 7)
            ? symbolsTable->item(row, 7)->text().toStdString()
            : std::string();
    const std::string actualArchive =
        symbolsTable->item(row, 8)
            ? symbolsTable->item(row, 8)->text().toStdString()
            : std::string();

    expectEqual(actualName, expected.name, "symbol name for row");
    expectEqual(actualSize, expected.size, "symbol size for row");
    expectEqual(actualValue, expected.value, "symbol value for row");
    expectEqual(actualType, expected.type, "symbol type for row");
    expectEqual(actualOutputSection, expected.outputSectionName,
                "symbol output section for row");
    expectEqual(actualInputSection, expected.inputSectionName,
                "symbol input section for row");
    expectEqual(actualInputFile, expected.inputFileName,
                "symbol input file for row");
    expectEqual(actualArchive, expected.archiveName, "symbol archive for row");

    std::cout << "SYM: " << actualName << "|" << actualSize << "|0x" << std::hex
              << actualValue << std::dec << "|" << actualType << "|"
              << actualOutputSection << "\n";
    ++expectedIndex;
  }

  DMFX::DMFXContext::deleteDefaultContext();
  if (Failures != 0)
    return 1;

  std::cout << "Output section symbols probe passed\n";
  return 0;
}
