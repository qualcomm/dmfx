// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QAction>
#include <QApplication>
#include <QByteArray>
#include <QHeaderView>
#include <QLineEdit>
#include <QTableWidgetItem>
#include <QToolBar>
#include <QToolButton>
#include <QWidget>

#include <dm/Charts/SummaryToolBar.h>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/RulesWindow.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Widgets/MapTableWidgetItem.h>
#include <dm/Widgets/MapTableWidgetLocaleItem.h>
#include <dm/Widgets/MatchedInputSectionsTableView.h>
#include <dm/Widgets/RuleSymbolsTableView.h>
#include <dm/Widgets/RulesTableView.h>

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {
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

QToolBar *findToolBar(QWidget &window, const QString &title) {
  for (QToolBar *toolBar : window.findChildren<QToolBar *>()) {
    if (toolBar && toolBar->windowTitle() == title)
      return toolBar;
  }
  return nullptr;
}

QAction *findAction(QToolBar &toolBar, const QString &objectName) {
  for (QAction *action : toolBar.actions()) {
    if (action && action->objectName() == objectName)
      return action;
  }
  return nullptr;
}

struct InputSectionRow {
  uint64_t id = 0;
  std::string sectionName;
  std::string fileName;
  uint64_t size = 0;
};

std::vector<InputSectionRow>
buildExpectedInputSectionsForRule(const DMFX::MapData &mapData,
                                  DMFX::MapDataTypes::RuleIDType ruleID) {
  std::vector<InputSectionRow> rows;
  const auto &inputSections = mapData.getInputSectionVector();
  for (size_t index = 0; index < inputSections.size(); ++index) {
    const auto &section = inputSections[index];
    if (section.linker_script_rule_id != ruleID)
      continue;
    InputSectionRow row;
    row.id = index;
    row.sectionName = mapData.getInputSectionNameFromID(
        static_cast<DMFX::MapDataTypes::InputSectionIDType>(index));
    row.fileName = mapData.getInputFileNameFromID(
        static_cast<DMFX::MapDataTypes::InputTableIDType>(
            section.input_file_id));
    row.size = section.section_size;
    rows.push_back(std::move(row));
  }
  return rows;
}

struct SymbolRow {
  std::string name;
  uint64_t size = 0;
  std::string type;
  std::string binding;
};

std::vector<SymbolRow> buildExpectedSymbolsForInputSection(
    const DMFX::MapData &mapData,
    DMFX::MapDataTypes::InputSectionIDType inputSectionID) {
  std::vector<SymbolRow> rows;
  for (const auto &symbol : mapData.getResolvedSymbolVector()) {
    if (symbol.input_section_id != inputSectionID)
      continue;
    SymbolRow row;
    row.name = mapData.getSymbolName(symbol);
    row.size = symbol.symbol_size;
    row.type = mapData.getSymbolTypeString(symbol);
    row.binding = mapData.getSymbolBindingString(symbol);
    rows.push_back(std::move(row));
  }
  return rows;
}

} // namespace

TEST(RulesView, DisplaysAndFiltersMatchedInputsAndSymbols) {
  const int argc = DMFXTest::argumentCount();
  char **argv = DMFXTest::arguments();
  auto &app = *static_cast<QApplication *>(QCoreApplication::instance());
  if (argc != 2) {
    std::cerr << "usage: " << argv[0] << " <map-file>\n";
    FAIL() << "Invalid probe arguments";
  }

  DMFX::MapConfig config;
  config.setMapFileName(argv[1]);
  DMFX::MapData mapData(&config);
  EXPECT_EQ(0, static_cast<uint64_t>(mapData.readBinaryMap()))
      << "readBinaryMap";

  DMFX::DMFXInfo dInfo;

  // 1. Verify the toolbar launches the Rules window.
  DMFX::SummaryWindow summaryWindow(&config, &dInfo, &mapData);
  auto *toolbar = findToolBar(summaryWindow, QStringLiteral("SummaryToolBar"));
  EXPECT_NE(nullptr, toolbar) << "find summary toolbar";
  DMFX::RulesWindow *launchedRulesWindow = nullptr;
  if (toolbar) {
    QAction *rulesAction = findAction(*toolbar, QStringLiteral("RulesAction"));
    EXPECT_NE(nullptr, rulesAction) << "find Rules toolbar action";
    if (rulesAction) {
      rulesAction->trigger();
      app.processEvents();
      launchedRulesWindow = summaryWindow.getRulesWindowForTesting();
    }
  }
  EXPECT_NE(nullptr, launchedRulesWindow)
      << "Rules toolbar action opens Rules window";

  // 2. Build a standalone Rules window for the table-linkage checks.
  DMFX::RulesWindow rulesWindow(&config, &dInfo, &mapData, nullptr);
  EXPECT_TRUE(rulesWindow.validateWindow()) << "validate rules window";

  auto *rulesTable = rulesWindow.findChild<DMFX::RulesTableView *>(
      QStringLiteral("RulesTableView"));
  EXPECT_NE(nullptr, rulesTable) << "find rules table";
  if (!rulesTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  int selectedRow = -1;
  DMFX::MapDataTypes::RuleIDType selectedRuleID = 0;
  std::vector<InputSectionRow> expectedInputSections;
  auto *rulesTableWidget =
      rulesTable->findChild<DMFX::MapTableView *>(QStringLiteral("RulesTable"));
  EXPECT_NE(nullptr, rulesTableWidget) << "find rules table widget";
  if (!rulesTableWidget) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }
  EXPECT_TRUE(rulesTableWidget->isSortingEnabled())
      << "rules table enables sorting after population";
  EXPECT_EQ(3, rulesTableWidget->columnCount()) << "rules table column count";
  EXPECT_EQ(QStringLiteral("Matched Sections"),
            rulesTableWidget->horizontalHeaderItem(2)->text())
      << "matched section count column header";
  for (Qt::SortOrder order : {Qt::AscendingOrder, Qt::DescendingOrder}) {
    rulesTableWidget->sortItems(2, order);
    uint64_t previousCount =
        order == Qt::AscendingOrder ? 0 : std::numeric_limits<uint64_t>::max();
    for (int row = 0; row < rulesTableWidget->rowCount(); ++row) {
      auto *countItem = dynamic_cast<DMFX::MapTableWidgetLocaleItem *>(
          rulesTableWidget->item(row, 2));
      EXPECT_NE(nullptr, countItem) << "matched count uses numeric item";
      if (!countItem)
        continue;
      EXPECT_FALSE(rulesTableWidget->item(row, 0)->text().trimmed().isEmpty() &&
                   rulesTableWidget->item(row, 1)->text().trimmed().isEmpty())
          << "empty placeholder rules are omitted";
      EXPECT_FALSE(rulesTableWidget->item(row, 1)->toolTip().contains(
          QStringLiteral(", Origin:Internal-LinkerScript")))
          << "internal linker script rules are omitted";
      EXPECT_FALSE(rulesTableWidget->item(row, 1)->toolTip().contains(
          QStringLiteral("#Rule ")))
          << "rule tooltip omits rule number";
      auto *sectionItem = dynamic_cast<DMFX::MapTableWidgetItem *>(
          rulesTableWidget->item(row, 0));
      EXPECT_EQ(sectionItem->getTableDataID(), countItem->getTableDataID())
          << "count preserves rule id after sorting";
      const auto ruleID = static_cast<DMFX::MapDataTypes::RuleIDType>(
          countItem->getTableDataID());
      const uint64_t expectedCount =
          buildExpectedInputSectionsForRule(mapData, ruleID).size();
      const uint64_t count = parseSizeValue(countItem);
      EXPECT_EQ(expectedCount, count) << "matched section count for rule";
      QString displayedCount = countItem->text();
      displayedCount.remove(QLatin1Char(','));
      EXPECT_EQ(expectedCount, displayedCount.toULongLong())
          << "displayed matched section count";
      EXPECT_TRUE(order == Qt::AscendingOrder ? previousCount <= count
                                              : previousCount >= count)
          << "matched section count sorts numerically";
      previousCount = count;
    }
  }

  // 3. Verify the Rules toolbar exposes a Scratchpad action and a Rules
  // Filter, and that the filter hides/shows rows in the rules table.
  auto *rulesToolBar =
      rulesWindow.findChild<QToolBar *>(QStringLiteral("RulesToolBar"));
  EXPECT_NE(nullptr, rulesToolBar) << "find rules toolbar";
  if (rulesToolBar) {
    EXPECT_NE(nullptr,
              findAction(*rulesToolBar, QStringLiteral("ScratchPadAction")))
        << "find rules toolbar Scratchpad action";
    EXPECT_NE(nullptr, rulesToolBar->findChild<QToolButton *>(
                           QStringLiteral("ColumnsToolButton")))
        << "find rules Columns button";
  }

  auto *rulesFilterInput =
      rulesWindow.findChild<QLineEdit *>(QStringLiteral("RulesFilterInput"));
  EXPECT_NE(nullptr, rulesFilterInput) << "find rules filter input";
  if (rulesFilterInput && rulesTableWidget->rowCount() > 0) {
    rulesFilterInput->setText(
        QStringLiteral("__no_rule_matches_this_pattern__"));
    app.processEvents();
    bool anyVisible = false;
    for (int row = 0; row < rulesTableWidget->rowCount(); ++row)
      anyVisible = anyVisible || !rulesTableWidget->isRowHidden(row);
    EXPECT_FALSE(anyVisible) << "rules filter hides non-matching rows";

    rulesFilterInput->clear();
    app.processEvents();
    bool allVisible = true;
    for (int row = 0; row < rulesTableWidget->rowCount(); ++row)
      allVisible = allVisible && !rulesTableWidget->isRowHidden(row);
    EXPECT_TRUE(allVisible) << "clearing rules filter shows all rows";
  }

  for (int row = 0; row < rulesTableWidget->rowCount(); ++row) {
    auto *sectionItem = dynamic_cast<DMFX::MapTableWidgetItem *>(
        rulesTableWidget->item(row, 0));
    auto *ruleItem = dynamic_cast<DMFX::MapTableWidgetItem *>(
        rulesTableWidget->item(row, 1));
    EXPECT_NE(nullptr, sectionItem) << "rule row has output section item";
    EXPECT_NE(nullptr, ruleItem) << "rule row has rule item";
    if (!sectionItem || !ruleItem)
      continue;
    EXPECT_EQ(ruleItem->getTableDataID(), sectionItem->getTableDataID())
        << "rule row columns have matching rule ids";

    const QString ruleText = ruleItem->text();
    const auto ruleID =
        static_cast<DMFX::MapDataTypes::RuleIDType>(ruleItem->getTableDataID());
    const auto &rule = mapData.getRuleVector().at(ruleID);
    const QString storedRuleText =
        QString::fromStdString(mapData.getStringFromId(rule.rule_string_id));
    const int ruleMetadataIndex =
        storedRuleText.indexOf(QStringLiteral(" #Rule "));
    QString expectedRuleText = storedRuleText;
    if (ruleMetadataIndex >= 0) {
      expectedRuleText = storedRuleText.left(ruleMetadataIndex).trimmed();
      if (expectedRuleText.endsWith(QLatin1Char(',')))
        expectedRuleText.chop(1);
      expectedRuleText = expectedRuleText.trimmed();
    }
    EXPECT_EQ(expectedRuleText, ruleText)
        << "rule text contains only rule string";
    QString expectedRuleTooltip =
        expectedRuleText + QStringLiteral(", Origin:Unavailable");
    if (ruleMetadataIndex >= 0) {
      const int originStart =
          storedRuleText.indexOf(QLatin1Char(','), ruleMetadataIndex);
      const int originEnd =
          storedRuleText.indexOf(QLatin1Char(','), originStart + 1);
      QString originText = QStringLiteral("Origin:Unavailable");
      if (originStart >= 0) {
        const QString origin =
            (originEnd < 0 ? storedRuleText.mid(originStart + 1)
                           : storedRuleText.mid(originStart + 1,
                                                originEnd - originStart - 1))
                .trimmed();
        if (!origin.isEmpty())
          originText = QStringLiteral("Origin:") + origin;
      }
      expectedRuleTooltip =
          expectedRuleText + QStringLiteral(", ") + originText;
    }
    EXPECT_EQ(expectedRuleTooltip.toStdString(),
              ruleItem->toolTip().toStdString())
        << "rule tooltip preserves rule text and labeled origin";
    EXPECT_FALSE(ruleText.contains(QStringLiteral("#Rule ")))
        << "rule text omits rule metadata";
    EXPECT_FALSE(ruleText.contains(QStringLiteral(".lcs")))
        << "rule text omits origin file name";

    auto rowsForRule = buildExpectedInputSectionsForRule(mapData, ruleID);
    if (rowsForRule.empty())
      continue;

    bool hasSymbol = false;
    for (const auto &inputSectionRow : rowsForRule) {
      if (!buildExpectedSymbolsForInputSection(
               mapData, static_cast<DMFX::MapDataTypes::InputSectionIDType>(
                            inputSectionRow.id))
               .empty()) {
        hasSymbol = true;
        break;
      }
    }
    if (!hasSymbol)
      continue;

    selectedRow = row;
    selectedRuleID = ruleID;
    expectedInputSections = std::move(rowsForRule);
    break;
  }

  EXPECT_TRUE(selectedRow >= 0) << "find rule row with matched input sections";
  if (selectedRow < 0) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  rulesTable->handleRuleCellClick(selectedRow, 2);
  app.processEvents();

  auto *matchedInputSectionsTable =
      rulesWindow.findChild<DMFX::MatchedInputSectionsTableView *>(
          QStringLiteral("MatchedInputSectionsTableView"));
  EXPECT_NE(nullptr, matchedInputSectionsTable)
      << "find matched input sections table";
  if (!matchedInputSectionsTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  auto *matchedTable =
      matchedInputSectionsTable->findChild<DMFX::MapTableView *>(
          QStringLiteral("MatchedInputSectionsTable"));
  EXPECT_NE(nullptr, matchedTable) << "find matched input sections widget";
  if (!matchedTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  auto *matchedHeader = matchedTable->horizontalHeader();
  EXPECT_TRUE(matchedTable->wordWrap())
      << "matched input sections table wraps text";
  EXPECT_TRUE(matchedHeader->sectionResizeMode(0) == QHeaderView::Stretch &&
              matchedHeader->sectionResizeMode(1) == QHeaderView::Stretch &&
              matchedHeader->sectionResizeMode(2) == QHeaderView::Stretch)
      << "matched input section columns share available width";
  EXPECT_EQ(QHeaderView::ResizeToContents,
            matchedTable->verticalHeader()->sectionResizeMode(0))
      << "matched input section rows resize for wrapped text";

  EXPECT_EQ(static_cast<uint64_t>(expectedInputSections.size()),
            static_cast<uint64_t>(matchedTable->rowCount()))
      << "matched input section row count";
  EXPECT_TRUE(
      isSizeHeader(matchedTable->horizontalHeaderItem(2)->text(), "Size"))
      << "matched input section size header";

  int selectedInputSectionRow = -1;
  DMFX::MapDataTypes::InputSectionIDType selectedInputSectionID = 0;
  std::vector<SymbolRow> expectedSymbols;
  for (int row = 0; row < matchedTable->rowCount(); ++row) {
    auto *item =
        dynamic_cast<DMFX::MapTableWidgetItem *>(matchedTable->item(row, 0));
    EXPECT_NE(nullptr, item) << "matched input section row has item";
    if (!item)
      continue;

    const auto inputSectionID =
        static_cast<DMFX::MapDataTypes::InputSectionIDType>(
            item->getTableDataID());
    const auto it =
        std::find_if(expectedInputSections.begin(), expectedInputSections.end(),
                     [inputSectionID](const InputSectionRow &row) {
                       return row.id == static_cast<uint64_t>(inputSectionID);
                     });
    EXPECT_NE(expectedInputSections.end(), it)
        << "matched input section id is expected";
    if (it != expectedInputSections.end()) {
      EXPECT_EQ(it->sectionName,
                matchedTable->item(row, 0)->text().toStdString())
          << "matched input section name";
      EXPECT_EQ(it->fileName, matchedTable->item(row, 1)->text().toStdString())
          << "matched input section file name";
      EXPECT_EQ(it->size, parseSizeValue(matchedTable->item(row, 2)))
          << "matched input section size";
    }

    std::cout << "MATCHED: " << matchedTable->item(row, 0)->text().toStdString()
              << "\n";

    auto symbolsForSection =
        buildExpectedSymbolsForInputSection(mapData, inputSectionID);
    if (selectedInputSectionRow < 0 && !symbolsForSection.empty()) {
      selectedInputSectionRow = row;
      selectedInputSectionID = inputSectionID;
      expectedSymbols = std::move(symbolsForSection);
    }
  }

  EXPECT_TRUE(selectedInputSectionRow >= 0)
      << "find matched input section row with symbols";
  if (selectedInputSectionRow < 0) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  matchedInputSectionsTable->handleInputSectionCellClick(
      selectedInputSectionRow, 0);
  app.processEvents();

  auto *ruleSymbolsTableView =
      rulesWindow.findChild<DMFX::RuleSymbolsTableView *>(
          QStringLiteral("RuleSymbolsTableView"));
  EXPECT_NE(nullptr, ruleSymbolsTableView) << "find rule symbols table";
  if (!ruleSymbolsTableView) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  auto *symbolsTable = ruleSymbolsTableView->findChild<DMFX::MapTableView *>(
      QStringLiteral("RuleSymbolsTable"));
  EXPECT_NE(nullptr, symbolsTable) << "find rule symbols widget";
  if (!symbolsTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    FAIL() << "Cannot continue this scenario";
  }

  EXPECT_EQ(static_cast<uint64_t>(expectedSymbols.size()),
            static_cast<uint64_t>(symbolsTable->rowCount()))
      << "rule symbols row count";
  EXPECT_TRUE(
      isSizeHeader(symbolsTable->horizontalHeaderItem(1)->text(), "Size"))
      << "rule symbols size header";

  for (int row = 0; row < symbolsTable->rowCount(); ++row) {
    const std::string actualName =
        symbolsTable->item(row, 0)
            ? symbolsTable->item(row, 0)->text().toStdString()
            : std::string();
    const uint64_t actualSize = parseSizeValue(symbolsTable->item(row, 1));
    const std::string actualType =
        symbolsTable->item(row, 3)
            ? symbolsTable->item(row, 3)->text().toStdString()
            : std::string();
    const std::string actualBinding =
        symbolsTable->item(row, 4)
            ? symbolsTable->item(row, 4)->text().toStdString()
            : std::string();

    const auto it = std::find_if(
        expectedSymbols.begin(), expectedSymbols.end(),
        [&actualName](const SymbolRow &row) { return row.name == actualName; });
    EXPECT_NE(expectedSymbols.end(), it) << "rule symbol name is expected";
    if (it != expectedSymbols.end()) {
      EXPECT_EQ(it->size, actualSize) << "rule symbol size for row";
      EXPECT_EQ(it->type, actualType) << "rule symbol type for row";
      EXPECT_EQ(it->binding, actualBinding) << "rule symbol binding for row";
    }

    std::cout << "RULESYM: " << actualName << "|" << actualSize << "|"
              << actualType << "|" << actualBinding << "\n";
  }

  DMFX::DMFXContext::deleteDefaultContext();
  if (testing::Test::HasFailure())
    return;

  std::cout << "Rules view probe passed\n";
}
