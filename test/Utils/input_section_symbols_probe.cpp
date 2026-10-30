#include <QApplication>
#include <QByteArray>
#include <QStatusBar>
#include <QTableWidgetItem>

#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/InputSectionWindow.h>
#include <dm/Layout/SymbolsWindow.h>
#include <dm/Widgets/InputSectionsTableView.h>
#include <dm/Widgets/MapTableWidgetItem.h>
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

std::vector<SymbolRow> buildExpectedSymbolsForInputSection(
    const DMFX::MapData &mapData,
    DMFX::MapDataTypes::InputSectionIDType inputSectionID) {
  std::vector<SymbolRow> rows;
  const auto &symbols = mapData.getResolvedSymbolVector();
  for (size_t index = 0; index < symbols.size(); ++index) {
    const auto &symbol = symbols[index];
    if (symbol.input_section_id != inputSectionID)
      continue;

    const std::string symbolName = mapData.getSymbolName(symbol);
    if (symbolName.empty())
      continue;

    SymbolRow row;
    row.id = static_cast<uint64_t>(index);
    row.name = symbolName;
    row.size = symbol.symbol_size;
    row.value = symbol.symbol_value;
    row.type = mapData.getSymbolTypeString(symbol);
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

  if (argc != 3 || std::string(argv[1]) != "--archive") {
    std::cerr << "usage: " << argv[0] << " --archive <archive-file>\n";
    return 2;
  }

  DMFX::MapConfig config;
  config.setArchiveFileName(argv[2]);
  DMFX::MapData mapData(&config);
  expectEqual(static_cast<uint64_t>(mapData.readBinaryMap()), 0,
              "readBinaryMap");

  DMFX::DMFXInfo dInfo;
  DMFX::InputSectionWindow inputSectionWindow(&config, &dInfo, &mapData,
                                              nullptr);
  expectTrue(inputSectionWindow.validateWindow(),
             "validate input sections view");

  auto *inputSectionTable = inputSectionWindow.getInputSectionsTableView();
  expectTrue(inputSectionTable != nullptr, "find input sections table");
  if (!inputSectionTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  expectEqual(static_cast<uint64_t>(inputSectionTable->columnCount()), 9,
              "input sections column count");
  expectTrue(
      isSizeHeader(inputSectionTable->horizontalHeaderItem(1)->text(), "Size"),
      "input section size header");
  for (int column = 0; column < inputSectionTable->columnCount(); ++column) {
    const auto *header = inputSectionTable->horizontalHeaderItem(column);
    const std::string headerText = header ? header->text().toStdString() : "";
    expectTrue(headerText != "Segment" && headerText != "Segment Name",
               "input sections table has no segment column");
  }

  DMFX::MapDataTypes::InputSectionIDType selectedInputSectionID = 0;
  std::string selectedInputSectionName;
  std::string expectedInputFileName;
  std::string expectedArchiveName;
  std::vector<SymbolRow> expectedRows;

  const auto &inputSections = mapData.getInputSectionVector();
  for (size_t index = 0; index < inputSections.size(); ++index) {
    const auto &inputSection = inputSections[index];
    const std::string inputSectionName =
        mapData.getInputSectionName(inputSection);
    if (inputSectionName.empty())
      continue;

    auto rowsForSection = buildExpectedSymbolsForInputSection(
        mapData, static_cast<DMFX::MapDataTypes::InputSectionIDType>(index));
    if (rowsForSection.empty())
      continue;
    if (rowsForSection.size() <= expectedRows.size())
      continue;

    selectedInputSectionID =
        static_cast<DMFX::MapDataTypes::InputSectionIDType>(index);
    selectedInputSectionName = inputSectionName;
    expectedInputFileName = mapData.getInputFileNameFromID(
        static_cast<DMFX::MapDataTypes::InputTableIDType>(
            inputSection.input_file_id));
    expectedArchiveName = mapData.getArchiveNameFromInputFileID(
        static_cast<DMFX::MapDataTypes::InputTableIDType>(
            inputSection.input_file_id));
    expectedRows = std::move(rowsForSection);
  }

  expectTrue(!selectedInputSectionName.empty(),
             "find input section row with symbols");
  expectTrue(!expectedInputFileName.empty(), "expected input object file");
  expectTrue(!expectedArchiveName.empty(), "expected archive file");
  expectTrue(!expectedRows.empty(), "expected symbol rows non-empty");
  if (selectedInputSectionName.empty() || expectedInputFileName.empty() ||
      expectedArchiveName.empty() || expectedRows.empty()) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  int selectedTableRow = -1;
  for (int row = 0; row < inputSectionTable->rowCount(); ++row) {
    auto *tableItem = dynamic_cast<DMFX::MapTableWidgetItem *>(
        inputSectionTable->item(row, 0));
    if (!tableItem)
      continue;
    if (tableItem->getTableDataID() != selectedInputSectionID)
      continue;
    selectedTableRow = row;
    break;
  }
  expectTrue(selectedTableRow >= 0,
             "find selected row in input sections table");
  if (selectedTableRow < 0) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  const std::string tableSectionName =
      inputSectionTable->item(selectedTableRow, 0)
          ? inputSectionTable->item(selectedTableRow, 0)->text().toStdString()
          : std::string();
  const std::string tableInputFileName =
      inputSectionTable->item(selectedTableRow, 7)
          ? inputSectionTable->item(selectedTableRow, 7)->text().toStdString()
          : std::string();
  const std::string tableArchiveName =
      inputSectionTable->item(selectedTableRow, 8)
          ? inputSectionTable->item(selectedTableRow, 8)->text().toStdString()
          : std::string();
  expectEqual(tableSectionName, selectedInputSectionName,
              "input section table section name");
  expectEqual(tableInputFileName, expectedInputFileName,
              "input section table origin object file");
  expectEqual(tableArchiveName, expectedArchiveName,
              "input section table origin archive file");

  std::cout << "Selected input section: " << selectedInputSectionName << "\n";
  std::cout << "Origin mapping: object=" << tableInputFileName
            << ",archive=" << tableArchiveName << "\n";

  inputSectionTable->handleInputSectionCellClick(selectedTableRow, 0);
  app.processEvents();

  DMFX::SymbolsWindow *symbolsWindow =
      inputSectionWindow.getSymbolsWindowForTesting();
  expectTrue(symbolsWindow != nullptr,
             "input section click opens Symbols window");
  if (!symbolsWindow) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  const std::string symbolsTitle = symbolsWindow->windowTitle().toStdString();
  expectTrue(symbolsTitle.find(selectedInputSectionName) != std::string::npos,
             "symbols title contains selected input section");
  std::cout << "Symbols title: " << symbolsTitle << "\n";

  DMFX::SymbolsTableView *symbolsTable = symbolsWindow->getSymbolsTableView();
  expectTrue(symbolsTable != nullptr, "symbols table exists");
  if (!symbolsTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  expectTrue(symbolsWindow->statusBar()->currentMessage() ==
                 QStringLiteral("Idle"),
             "symbols window leaves waiting state after input section click");

  expectEqual(static_cast<uint64_t>(symbolsTable->columnCount()), 9,
              "symbols column count");
  expectTrue(
      isSizeHeader(symbolsTable->horizontalHeaderItem(1)->text(), "Size"),
      "symbols size header");
  for (int column = 0; column < symbolsTable->columnCount(); ++column) {
    const auto *header = symbolsTable->horizontalHeaderItem(column);
    const std::string headerText = header ? header->text().toStdString() : "";
    expectTrue(headerText != "Segment" && headerText != "Segment Name",
               "symbols table has no segment column");
  }

  size_t visibleCount = 0;
  for (int row = 0; row < symbolsTable->rowCount(); ++row)
    visibleCount += symbolsTable->isRowHidden(row) ? 0 : 1;
  expectEqual(visibleCount, expectedRows.size(), "filtered symbol row count");
  std::cout << "Filtered symbol count: " << visibleCount << "\n";

  size_t expectedIndex = 0;
  for (int row = 0; row < symbolsTable->rowCount(); ++row) {
    if (symbolsTable->isRowHidden(row))
      continue;
    expectTrue(expectedIndex < expectedRows.size(),
               "visible symbol row index in expected range");
    if (expectedIndex >= expectedRows.size())
      break;

    auto *symbolItem =
        dynamic_cast<DMFX::MapTableWidgetItem *>(symbolsTable->item(row, 0));
    expectTrue(symbolItem != nullptr, "visible symbol table item exists");
    if (!symbolItem)
      continue;

    const uint64_t symbolID = symbolItem->getTableDataID();
    const auto &symbols = mapData.getResolvedSymbolVector();
    expectTrue(symbolID < symbols.size(), "visible symbol ID is in map data");
    if (symbolID >= symbols.size())
      continue;
    expectEqual(static_cast<uint64_t>(symbols[symbolID].input_section_id),
                static_cast<uint64_t>(selectedInputSectionID),
                "visible symbol belongs to selected input section");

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
    expectEqual(actualInputSection, expected.inputSectionName,
                "symbol input section for row");
    expectEqual(actualInputFile, expected.inputFileName,
                "symbol input file for row");
    expectEqual(actualArchive, expected.archiveName, "symbol archive for row");

    std::cout << "SYM: " << actualName << "|" << actualSize << "|0x" << std::hex
              << actualValue << std::dec << "|" << actualInputSection << "|"
              << actualInputFile << "|" << actualArchive << "\n";
    ++expectedIndex;
  }

  DMFX::DMFXContext::deleteDefaultContext();
  if (Failures != 0)
    return 1;

  std::cout << "Input section symbols probe passed\n";
  return 0;
}
