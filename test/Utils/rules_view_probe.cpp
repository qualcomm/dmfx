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
int Failures = 0;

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

  // 1. Verify the toolbar launches the Rules window.
  DMFX::SummaryWindow summaryWindow(&config, &dInfo, &mapData);
  auto *toolbar = findToolBar(summaryWindow, QStringLiteral("SummaryToolBar"));
  expectTrue(toolbar != nullptr, "find summary toolbar");
  DMFX::RulesWindow *launchedRulesWindow = nullptr;
  if (toolbar) {
    QAction *rulesAction = findAction(*toolbar, QStringLiteral("RulesAction"));
    expectTrue(rulesAction != nullptr, "find Rules toolbar action");
    if (rulesAction) {
      rulesAction->trigger();
      app.processEvents();
      launchedRulesWindow = summaryWindow.getRulesWindowForTesting();
    }
  }
  expectTrue(launchedRulesWindow != nullptr,
             "Rules toolbar action opens Rules window");

  // 2. Build a standalone Rules window for the table-linkage checks.
  DMFX::RulesWindow rulesWindow(&config, &dInfo, &mapData, nullptr);
  expectTrue(rulesWindow.validateWindow(), "validate rules window");

  auto *rulesTable = rulesWindow.findChild<DMFX::RulesTableView *>(
      QStringLiteral("RulesTableView"));
  expectTrue(rulesTable != nullptr, "find rules table");
  if (!rulesTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  int selectedRow = -1;
  DMFX::MapDataTypes::RuleIDType selectedRuleID = 0;
  std::vector<InputSectionRow> expectedInputSections;
  auto *rulesTableWidget =
      rulesTable->findChild<DMFX::MapTableView *>(QStringLiteral("RulesTable"));
  expectTrue(rulesTableWidget != nullptr, "find rules table widget");
  if (!rulesTableWidget) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }
  expectTrue(rulesTableWidget->isSortingEnabled(),
             "rules table enables sorting after population");

  // 3. Verify the Rules toolbar exposes a Scratchpad action and a Rules
  // Filter, and that the filter hides/shows rows in the rules table.
  auto *rulesToolBar =
      rulesWindow.findChild<QToolBar *>(QStringLiteral("RulesToolBar"));
  expectTrue(rulesToolBar != nullptr, "find rules toolbar");
  if (rulesToolBar) {
    expectTrue(findAction(*rulesToolBar, QStringLiteral("ScratchPadAction")) !=
                   nullptr,
               "find rules toolbar Scratchpad action");
    expectTrue(rulesToolBar->findChild<QToolButton *>(
                   QStringLiteral("ColumnsToolButton")) != nullptr,
               "find rules Columns button");
  }

  auto *rulesFilterInput =
      rulesWindow.findChild<QLineEdit *>(QStringLiteral("RulesFilterInput"));
  expectTrue(rulesFilterInput != nullptr, "find rules filter input");
  if (rulesFilterInput && rulesTableWidget->rowCount() > 0) {
    rulesFilterInput->setText(
        QStringLiteral("__no_rule_matches_this_pattern__"));
    app.processEvents();
    bool anyVisible = false;
    for (int row = 0; row < rulesTableWidget->rowCount(); ++row)
      anyVisible = anyVisible || !rulesTableWidget->isRowHidden(row);
    expectTrue(!anyVisible, "rules filter hides non-matching rows");

    rulesFilterInput->clear();
    app.processEvents();
    bool allVisible = true;
    for (int row = 0; row < rulesTableWidget->rowCount(); ++row)
      allVisible = allVisible && !rulesTableWidget->isRowHidden(row);
    expectTrue(allVisible, "clearing rules filter shows all rows");
  }

  for (int row = 0; row < rulesTableWidget->rowCount(); ++row) {
    auto *sectionItem = dynamic_cast<DMFX::MapTableWidgetItem *>(
        rulesTableWidget->item(row, 0));
    auto *ruleItem = dynamic_cast<DMFX::MapTableWidgetItem *>(
        rulesTableWidget->item(row, 1));
    expectTrue(sectionItem != nullptr, "rule row has output section item");
    expectTrue(ruleItem != nullptr, "rule row has rule item");
    if (!sectionItem || !ruleItem)
      continue;
    expectEqual(sectionItem->getTableDataID(), ruleItem->getTableDataID(),
                "rule row columns have matching rule ids");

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
    expectTrue(ruleText == expectedRuleText,
               "rule text contains only rule string");
    QString expectedRuleTooltip =
        expectedRuleText + QStringLiteral(", Origin:Unavailable");
    if (ruleMetadataIndex >= 0) {
      const int originStart =
          storedRuleText.indexOf(QLatin1Char(','), ruleMetadataIndex);
      const QString ruleNumber =
          (originStart < 0
               ? storedRuleText.mid(ruleMetadataIndex)
               : storedRuleText.mid(ruleMetadataIndex,
                                    originStart - ruleMetadataIndex))
              .trimmed();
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
      expectedRuleTooltip = expectedRuleText + QStringLiteral(", ") +
                            ruleNumber + QStringLiteral(", ") + originText;
    }
    expectEqual(ruleItem->toolTip().toStdString(),
                expectedRuleTooltip.toStdString(),
                "rule tooltip preserves rule metadata and labeled origin");
    expectTrue(!ruleText.contains(QStringLiteral("#Rule ")),
               "rule text omits rule metadata");
    expectTrue(!ruleText.contains(QStringLiteral(".lcs")),
               "rule text omits origin file name");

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

  expectTrue(selectedRow >= 0, "find rule row with matched input sections");
  if (selectedRow < 0) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  rulesTable->handleRuleCellClick(selectedRow, 1);
  app.processEvents();

  auto *matchedInputSectionsTable =
      rulesWindow.findChild<DMFX::MatchedInputSectionsTableView *>(
          QStringLiteral("MatchedInputSectionsTableView"));
  expectTrue(matchedInputSectionsTable != nullptr,
             "find matched input sections table");
  if (!matchedInputSectionsTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  auto *matchedTable =
      matchedInputSectionsTable->findChild<DMFX::MapTableView *>(
          QStringLiteral("MatchedInputSectionsTable"));
  expectTrue(matchedTable != nullptr, "find matched input sections widget");
  if (!matchedTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  auto *matchedHeader = matchedTable->horizontalHeader();
  expectTrue(matchedTable->wordWrap(),
             "matched input sections table wraps text");
  expectTrue(matchedHeader->sectionResizeMode(0) == QHeaderView::Stretch &&
                 matchedHeader->sectionResizeMode(1) == QHeaderView::Stretch &&
                 matchedHeader->sectionResizeMode(2) == QHeaderView::Stretch,
             "matched input section columns share available width");
  expectTrue(matchedTable->verticalHeader()->sectionResizeMode(0) ==
                 QHeaderView::ResizeToContents,
             "matched input section rows resize for wrapped text");

  expectEqual(static_cast<uint64_t>(matchedTable->rowCount()),
              static_cast<uint64_t>(expectedInputSections.size()),
              "matched input section row count");
  expectTrue(
      isSizeHeader(matchedTable->horizontalHeaderItem(2)->text(), "Size"),
      "matched input section size header");

  int selectedInputSectionRow = -1;
  DMFX::MapDataTypes::InputSectionIDType selectedInputSectionID = 0;
  std::vector<SymbolRow> expectedSymbols;
  for (int row = 0; row < matchedTable->rowCount(); ++row) {
    auto *item =
        dynamic_cast<DMFX::MapTableWidgetItem *>(matchedTable->item(row, 0));
    expectTrue(item != nullptr, "matched input section row has item");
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
    expectTrue(it != expectedInputSections.end(),
               "matched input section id is expected");
    if (it != expectedInputSections.end()) {
      expectEqual(matchedTable->item(row, 0)->text().toStdString(),
                  it->sectionName, "matched input section name");
      expectEqual(matchedTable->item(row, 1)->text().toStdString(),
                  it->fileName, "matched input section file name");
      expectEqual(parseSizeValue(matchedTable->item(row, 2)), it->size,
                  "matched input section size");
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

  expectTrue(selectedInputSectionRow >= 0,
             "find matched input section row with symbols");
  if (selectedInputSectionRow < 0) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  matchedInputSectionsTable->handleInputSectionCellClick(
      selectedInputSectionRow, 0);
  app.processEvents();

  auto *ruleSymbolsTableView =
      rulesWindow.findChild<DMFX::RuleSymbolsTableView *>(
          QStringLiteral("RuleSymbolsTableView"));
  expectTrue(ruleSymbolsTableView != nullptr, "find rule symbols table");
  if (!ruleSymbolsTableView) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  auto *symbolsTable = ruleSymbolsTableView->findChild<DMFX::MapTableView *>(
      QStringLiteral("RuleSymbolsTable"));
  expectTrue(symbolsTable != nullptr, "find rule symbols widget");
  if (!symbolsTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  expectEqual(static_cast<uint64_t>(symbolsTable->rowCount()),
              static_cast<uint64_t>(expectedSymbols.size()),
              "rule symbols row count");
  expectTrue(
      isSizeHeader(symbolsTable->horizontalHeaderItem(1)->text(), "Size"),
      "rule symbols size header");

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
    expectTrue(it != expectedSymbols.end(), "rule symbol name is expected");
    if (it != expectedSymbols.end()) {
      expectEqual(actualSize, it->size, "rule symbol size for row");
      expectEqual(actualType, it->type, "rule symbol type for row");
      expectEqual(actualBinding, it->binding, "rule symbol binding for row");
    }

    std::cout << "RULESYM: " << actualName << "|" << actualSize << "|"
              << actualType << "|" << actualBinding << "\n";
  }

  DMFX::DMFXContext::deleteDefaultContext();
  if (Failures != 0)
    return 1;

  std::cout << "Rules view probe passed\n";
  return 0;
}
