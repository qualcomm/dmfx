// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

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

TEST(InputSectionSymbols, DisplaysAndFiltersSymbolDetails) {
  const int argc = DMFXTest::argumentCount();
  char **argv = DMFXTest::arguments();
  auto &app = *static_cast<QApplication *>(QCoreApplication::instance());
  if (argc != 3 || std::string(argv[1]) != "--archive") {
    std::cerr << "usage: " << argv[0] << " --archive <archive-file>\n";
    FAIL() << "Invalid probe arguments";
  }

  DMFX::MapConfig config;
  config.setArchiveFileName(argv[2]);
  DMFX::MapData mapData(&config);
  EXPECT_EQ(0, static_cast<uint64_t>(mapData.readBinaryMap()))
      << "readBinaryMap";

  DMFX::DMFXInfo dInfo;
  DMFX::InputSectionWindow inputSectionWindow(&config, &dInfo, &mapData,
                                              nullptr);
  EXPECT_TRUE(inputSectionWindow.validateWindow())
      << "validate input sections view";

  auto *inputSectionTable = inputSectionWindow.getInputSectionsTableView();
  EXPECT_NE(nullptr, inputSectionTable) << "find input sections table";
  if (!inputSectionTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  EXPECT_EQ(9, static_cast<uint64_t>(inputSectionTable->columnCount()))
      << "input sections column count";
  EXPECT_TRUE(
      isSizeHeader(inputSectionTable->horizontalHeaderItem(1)->text(), "Size"))
      << "input section size header";
  for (int column = 0; column < inputSectionTable->columnCount(); ++column) {
    const auto *header = inputSectionTable->horizontalHeaderItem(column);
    const std::string headerText = header ? header->text().toStdString() : "";
    EXPECT_TRUE(headerText != "Segment" && headerText != "Segment Name")
        << "input sections table has no segment column";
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

  EXPECT_FALSE(selectedInputSectionName.empty())
      << "find input section row with symbols";
  EXPECT_FALSE(expectedInputFileName.empty()) << "expected input object file";
  EXPECT_FALSE(expectedArchiveName.empty()) << "expected archive file";
  EXPECT_FALSE(expectedRows.empty()) << "expected symbol rows non-empty";
  if (selectedInputSectionName.empty() || expectedInputFileName.empty() ||
      expectedArchiveName.empty() || expectedRows.empty()) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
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
  EXPECT_TRUE(selectedTableRow >= 0)
      << "find selected row in input sections table";
  if (selectedTableRow < 0) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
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
  EXPECT_EQ(selectedInputSectionName, tableSectionName)
      << "input section table section name";
  EXPECT_EQ(expectedInputFileName, tableInputFileName)
      << "input section table origin object file";
  EXPECT_EQ(expectedArchiveName, tableArchiveName)
      << "input section table origin archive file";

  std::cout << "Selected input section: " << selectedInputSectionName << "\n";
  std::cout << "Origin mapping: object=" << tableInputFileName
            << ",archive=" << tableArchiveName << "\n";

  inputSectionTable->handleInputSectionCellClick(selectedTableRow, 0);
  app.processEvents();

  DMFX::SymbolsWindow *symbolsWindow =
      inputSectionWindow.getSymbolsWindowForTesting();
  EXPECT_NE(nullptr, symbolsWindow)
      << "input section click opens Symbols window";
  if (!symbolsWindow) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  const std::string symbolsTitle = symbolsWindow->windowTitle().toStdString();
  EXPECT_NE(std::string::npos, symbolsTitle.find(selectedInputSectionName))
      << "symbols title contains selected input section";
  std::cout << "Symbols title: " << symbolsTitle << "\n";

  DMFX::SymbolsTableView *symbolsTable = symbolsWindow->getSymbolsTableView();
  EXPECT_NE(nullptr, symbolsTable) << "symbols table exists";
  if (!symbolsTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  EXPECT_EQ(QStringLiteral("Idle"),
            symbolsWindow->statusBar()->currentMessage())
      << "symbols window leaves waiting state after input section click";

  EXPECT_EQ(9, static_cast<uint64_t>(symbolsTable->columnCount()))
      << "symbols column count";
  EXPECT_TRUE(
      isSizeHeader(symbolsTable->horizontalHeaderItem(1)->text(), "Size"))
      << "symbols size header";
  for (int column = 0; column < symbolsTable->columnCount(); ++column) {
    const auto *header = symbolsTable->horizontalHeaderItem(column);
    const std::string headerText = header ? header->text().toStdString() : "";
    EXPECT_TRUE(headerText != "Segment" && headerText != "Segment Name")
        << "symbols table has no segment column";
  }

  size_t visibleCount = 0;
  for (int row = 0; row < symbolsTable->rowCount(); ++row)
    visibleCount += symbolsTable->isRowHidden(row) ? 0 : 1;
  EXPECT_EQ(expectedRows.size(), visibleCount) << "filtered symbol row count";
  std::cout << "Filtered symbol count: " << visibleCount << "\n";

  size_t expectedIndex = 0;
  for (int row = 0; row < symbolsTable->rowCount(); ++row) {
    if (symbolsTable->isRowHidden(row))
      continue;
    EXPECT_TRUE(expectedIndex < expectedRows.size())
        << "visible symbol row index in expected range";
    if (expectedIndex >= expectedRows.size())
      break;

    auto *symbolItem =
        dynamic_cast<DMFX::MapTableWidgetItem *>(symbolsTable->item(row, 0));
    EXPECT_NE(nullptr, symbolItem) << "visible symbol table item exists";
    if (!symbolItem)
      continue;

    const uint64_t symbolID = symbolItem->getTableDataID();
    const auto &symbols = mapData.getResolvedSymbolVector();
    EXPECT_TRUE(symbolID < symbols.size())
        << "visible symbol ID is in map data";
    if (symbolID >= symbols.size())
      continue;
    EXPECT_EQ(static_cast<uint64_t>(selectedInputSectionID),
              static_cast<uint64_t>(symbols[symbolID].input_section_id))
        << "visible symbol belongs to selected input section";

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

    EXPECT_EQ(expected.name, actualName) << "symbol name for row";
    EXPECT_EQ(expected.size, actualSize) << "symbol size for row";
    EXPECT_EQ(expected.value, actualValue) << "symbol value for row";
    EXPECT_EQ(expected.type, actualType) << "symbol type for row";
    EXPECT_EQ(expected.inputSectionName, actualInputSection)
        << "symbol input section for row";
    EXPECT_EQ(expected.inputFileName, actualInputFile)
        << "symbol input file for row";
    EXPECT_EQ(expected.archiveName, actualArchive) << "symbol archive for row";

    std::cout << "SYM: " << actualName << "|" << actualSize << "|0x" << std::hex
              << actualValue << std::dec << "|" << actualInputSection << "|"
              << actualInputFile << "|" << actualArchive << "\n";
    ++expectedIndex;
  }

  DMFX::DMFXContext::deleteDefaultContext();
  if (testing::Test::HasFailure())
    return;

  std::cout << "Input section symbols probe passed\n";
}
