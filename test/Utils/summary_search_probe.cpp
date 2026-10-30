#include <QApplication>
#include <QByteArray>
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QToolBar>
#include <QToolButton>

#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/SearchGridLayout.h>
#include <dm/Layout/SearchWindow.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Widgets/MapTableView.h>

#include <iostream>
#include <string>

namespace {
int Failures = 0;

void expectTrue(bool condition, const std::string &what) {
  if (condition)
    return;
  std::cerr << "FAIL: " << what << "\n";
  ++Failures;
}

void expectEqual(int actual, int expected, const std::string &what) {
  if (actual == expected)
    return;
  std::cerr << "FAIL: " << what << " expected " << expected << " got " << actual
            << "\n";
  ++Failures;
}

QToolBar *findSummaryToolbar(QWidget &window) {
  for (QToolBar *toolBar : window.findChildren<QToolBar *>()) {
    if (toolBar && toolBar->windowTitle() == QStringLiteral("SummaryToolBar"))
      return toolBar;
  }
  return nullptr;
}

bool matchesPattern(const QString &name, const QString &pattern,
                    bool useRegex) {
  if (pattern.isEmpty())
    return true;
  if (useRegex) {
    const QRegularExpression regex = QRegularExpression::fromWildcard(
        pattern, Qt::CaseSensitive,
        QRegularExpression::DefaultWildcardConversion);
    return regex.match(name).hasMatch();
  }
  return name.contains(pattern, Qt::CaseInsensitive);
}

QStringList collectExpectedSymbols(const DMFX::MapData &mapData,
                                   const QString &pattern, bool useRegex) {
  QStringList names;
  const auto &symbols = mapData.getResolvedSymbolVector();
  if (!symbols.empty()) {
    for (const auto &symbol : symbols) {
      const QString name =
          QString::fromStdString(mapData.getSymbolName(symbol));
      if (!name.isEmpty() && matchesPattern(name, pattern, useRegex))
        names.push_back(name);
    }
    return names;
  }

  for (const auto &symbol : mapData.getELFSymbolInfo()) {
    const QString name = QString::fromStdString(symbol.name);
    if (!name.isEmpty() && matchesPattern(name, pattern, useRegex))
      names.push_back(name);
  }
  return names;
}

QStringList collectExpectedInputSections(const DMFX::MapData &mapData,
                                         const QString &pattern,
                                         bool useRegex) {
  QStringList names;
  for (const auto &inputSection : mapData.getInputSectionVector()) {
    const QString name =
        QString::fromStdString(mapData.getInputSectionName(inputSection));
    if (!name.isEmpty() && matchesPattern(name, pattern, useRegex))
      names.push_back(name);
  }
  return names;
}

QStringList collectExpectedOutputSections(const DMFX::MapData &mapData,
                                          const QString &pattern,
                                          bool useRegex) {
  QStringList names;
  for (const auto *outputSection : mapData.getOutputSectionVector()) {
    if (!outputSection)
      continue;
    if (outputSection->output_section_size == 0)
      continue;
    const QString name =
        QString::fromStdString(mapData.getOutputSectionName(*outputSection));
    if (!name.isEmpty() && matchesPattern(name, pattern, useRegex))
      names.push_back(name);
  }
  return names;
}

QStringList collectExpectedSegments(const DMFX::MapData &mapData,
                                    const QString &pattern, bool useRegex) {
  QStringList names;
  for (const auto &segment : mapData.getSegmentVector()) {
    const QString name =
        QString::fromStdString(mapData.getSegmentName(segment));
    if (!name.isEmpty() && matchesPattern(name, pattern, useRegex))
      names.push_back(name);
  }
  return names;
}

QStringList readTableNames(const DMFX::MapTableView *table) {
  QStringList names;
  if (!table)
    return names;
  for (int row = 0; row < table->rowCount(); ++row) {
    if (table->isRowHidden(row))
      continue;
    const QTableWidgetItem *item = table->item(row, 0);
    if (item && !item->text().isEmpty())
      names.push_back(item->text());
  }
  return names;
}

bool checkFirstCellTooltip(const DMFX::MapTableView *table,
                           const std::string &what) {
  if (!table)
    return false;

  for (int row = 0; row < table->rowCount(); ++row) {
    if (table->isRowHidden(row))
      continue;
    const QTableWidgetItem *item = table->item(row, 0);
    if (!item)
      continue;
    if (item->text().isEmpty())
      continue;
    if (item->toolTip() == item->text())
      return true;
    std::cerr << "FAIL: " << what << " expected tooltip '"
              << item->text().toStdString() << "' got '"
              << item->toolTip().toStdString() << "'\n";
    ++Failures;
    return false;
  }

  std::cerr << "FAIL: " << what << " no non-empty row found\n";
  ++Failures;
  return false;
}

bool checkNamesEqual(QStringList actual, QStringList expected,
                     const std::string &what) {
  actual.sort(Qt::CaseInsensitive);
  expected.sort(Qt::CaseInsensitive);
  if (actual == expected)
    return true;
  std::cerr << "FAIL: " << what << " expected ["
            << expected.join("|").toStdString() << "] got ["
            << actual.join("|").toStdString() << "]\n";
  ++Failures;
  return false;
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
  expectEqual(mapData.readBinaryMap(), 0, "readBinaryMap");

  DMFX::DMFXInfo dInfo;
  DMFX::SummaryWindow summaryWindow(&config, &dInfo, &mapData, {}, nullptr);
  expectTrue(summaryWindow.validateWindow(), "validate summary window");

  QToolBar *toolBar = findSummaryToolbar(summaryWindow);
  expectTrue(toolBar != nullptr, "find summary toolbar");
  expectTrue(toolBar && toolBar->findChild<QToolButton *>(
                            QStringLiteral("ColumnsToolButton")) != nullptr,
             "find summary Columns button");
  if (!toolBar) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  auto *searchInput =
      toolBar->findChild<QLineEdit *>(QStringLiteral("SummarySearchInput"));
  auto *regexCheckBox =
      toolBar->findChild<QCheckBox *>(QStringLiteral("SummaryRegexCheckbox"));
  auto *searchButton =
      toolBar->findChild<QPushButton *>(QStringLiteral("SummarySearchButton"));
  expectTrue(searchInput != nullptr, "find summary search input");
  expectTrue(regexCheckBox != nullptr, "find summary wildcard checkbox");
  expectTrue(regexCheckBox &&
                 regexCheckBox->text() == QStringLiteral("Wildcard"),
             "summary wildcard checkbox label");
  expectTrue(searchButton != nullptr, "find summary search button");
  if (!searchInput || !regexCheckBox || !searchButton) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }
  std::cout << "Summary search controls found\n";

  searchInput->clear();
  regexCheckBox->setChecked(false);
  searchButton->click();
  app.processEvents();
  expectTrue(summaryWindow.getSearchWindowForTesting() == nullptr,
             "empty search does not open SearchWindow");
  std::cout << "Empty search does not open SearchWindow\n";

  const QString substringPattern = QStringLiteral("MAIN");
  searchInput->setText(substringPattern);
  regexCheckBox->setChecked(false);
  searchButton->click();
  app.processEvents();

  auto *searchWindow = summaryWindow.getSearchWindowForTesting();
  expectTrue(searchWindow != nullptr, "search opens SearchWindow");
  if (!searchWindow) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }
  expectTrue(searchWindow->validateWindow(), "validate SearchWindow");
  std::cout << "Search button opened SearchWindow\n";

  DMFX::SearchGridLayout *searchGridLayout =
      searchWindow->getSearchGridLayoutForTesting();
  expectTrue(searchGridLayout != nullptr, "get SearchGridLayout");
  if (!searchGridLayout) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  DMFX::MapTableView *symbolsTable = searchGridLayout->getSymbolsTableView();
  DMFX::MapTableView *inputSectionsTable =
      searchGridLayout->getInputSectionsTableView();
  DMFX::MapTableView *outputSectionsTable =
      searchGridLayout->getOutputSectionsTableView();
  DMFX::MapTableView *segmentsTable = searchGridLayout->getSegmentsTableView();
  expectTrue(symbolsTable != nullptr, "search symbols table exists");
  expectTrue(inputSectionsTable != nullptr,
             "search input sections table exists");
  expectTrue(outputSectionsTable != nullptr,
             "search output sections table exists");
  expectTrue(segmentsTable != nullptr, "search segments table exists");

  expectTrue(searchGridLayout->itemAtPosition(0, 0) &&
                 searchGridLayout->itemAtPosition(0, 0)->widget() ==
                     symbolsTable,
             "symbols table at (0,0)");
  expectTrue(searchGridLayout->itemAtPosition(0, 1) &&
                 searchGridLayout->itemAtPosition(0, 1)->widget() ==
                     inputSectionsTable,
             "input sections table at (0,1)");
  expectTrue(searchGridLayout->itemAtPosition(1, 0) &&
                 searchGridLayout->itemAtPosition(1, 0)->widget() ==
                     outputSectionsTable,
             "output sections table at (1,0)");
  expectTrue(searchGridLayout->itemAtPosition(1, 1) &&
                 searchGridLayout->itemAtPosition(1, 1)->widget() ==
                     segmentsTable,
             "segments table at (1,1)");
  expectEqual(static_cast<uint64_t>(symbolsTable->columnCount()), 9,
              "Symbols table column count");
  expectEqual(static_cast<uint64_t>(inputSectionsTable->columnCount()), 9,
              "Input Sections table column count");
  expectEqual(static_cast<uint64_t>(outputSectionsTable->columnCount()), 11,
              "Output Sections table column count");
  expectEqual(static_cast<uint64_t>(segmentsTable->columnCount()), 10,
              "Segments table column count");
  std::cout << "Search grid layout placement verified\n";
  std::cout << "Search table columns: symbols=" << symbolsTable->columnCount()
            << ",input=" << inputSectionsTable->columnCount()
            << ",output=" << outputSectionsTable->columnCount()
            << ",segments=" << segmentsTable->columnCount() << "\n";

  const QStringList expectedSubstringSymbols =
      collectExpectedSymbols(mapData, substringPattern, false);
  const QStringList expectedSubstringInputSections =
      collectExpectedInputSections(mapData, substringPattern, false);
  const QStringList expectedSubstringOutputSections =
      collectExpectedOutputSections(mapData, substringPattern, false);
  const QStringList expectedSubstringSegments =
      collectExpectedSegments(mapData, substringPattern, false);

  checkNamesEqual(readTableNames(symbolsTable), expectedSubstringSymbols,
                  "substring symbols");
  checkNamesEqual(readTableNames(inputSectionsTable),
                  expectedSubstringInputSections, "substring input sections");
  checkNamesEqual(readTableNames(outputSectionsTable),
                  expectedSubstringOutputSections, "substring output sections");
  checkNamesEqual(readTableNames(segmentsTable), expectedSubstringSegments,
                  "substring segments");
  expectEqual(expectedSubstringSymbols.size(), 1, "substring symbol count");
  expectEqual(expectedSubstringInputSections.size(), 0,
              "substring input section count");
  expectEqual(expectedSubstringOutputSections.size(), 0,
              "substring output section count");
  expectEqual(expectedSubstringSegments.size(), 0, "substring segment count");
  checkFirstCellTooltip(symbolsTable, "symbols tooltip");
  std::cout << "Search substring tooltip verified\n";
  std::cout << "Search substring case-insensitive verified\n";
  std::cout << "Search substring matches: symbols="
            << expectedSubstringSymbols.size()
            << ",input=" << expectedSubstringInputSections.size()
            << ",output=" << expectedSubstringOutputSections.size()
            << ",segments=" << expectedSubstringSegments.size() << "\n";

  const QString wildcardPattern = QStringLiteral("*segment");
  searchInput->setText(wildcardPattern);
  regexCheckBox->setChecked(true);
  searchButton->click();
  app.processEvents();

  const QStringList expectedWildcardSymbols =
      collectExpectedSymbols(mapData, wildcardPattern, true);
  const QStringList expectedWildcardInputSections =
      collectExpectedInputSections(mapData, wildcardPattern, true);
  const QStringList expectedWildcardOutputSections =
      collectExpectedOutputSections(mapData, wildcardPattern, true);
  const QStringList expectedWildcardSegments =
      collectExpectedSegments(mapData, wildcardPattern, true);

  checkNamesEqual(readTableNames(symbolsTable), expectedWildcardSymbols,
                  "wildcard symbols");
  checkNamesEqual(readTableNames(inputSectionsTable),
                  expectedWildcardInputSections, "wildcard input sections");
  checkNamesEqual(readTableNames(outputSectionsTable),
                  expectedWildcardOutputSections, "wildcard output sections");
  checkNamesEqual(readTableNames(segmentsTable), expectedWildcardSegments,
                  "wildcard segments");
  expectEqual(expectedWildcardSymbols.size(), 0, "wildcard symbol count");
  expectEqual(expectedWildcardInputSections.size(), 0,
              "wildcard input section count");
  expectEqual(expectedWildcardOutputSections.size(), 0,
              "wildcard output section count");
  expectEqual(expectedWildcardSegments.size(), 3, "wildcard segment count");
  checkFirstCellTooltip(segmentsTable, "segments tooltip");
  std::cout << "Search wildcard tooltip verified\n";

  searchInput->setText(QStringLiteral("*SEGMENT"));
  searchButton->click();
  app.processEvents();
  expectEqual(readTableNames(symbolsTable).size(), 0,
              "case-mismatched wildcard symbol count");
  expectEqual(readTableNames(inputSectionsTable).size(), 0,
              "case-mismatched wildcard input section count");
  expectEqual(readTableNames(outputSectionsTable).size(), 0,
              "case-mismatched wildcard output section count");
  expectEqual(readTableNames(segmentsTable).size(), 0,
              "case-mismatched wildcard segment count");
  std::cout << "Search wildcard case-sensitive verified\n";
  std::cout << "Search wildcard matches: symbols="
            << expectedWildcardSymbols.size()
            << ",input=" << expectedWildcardInputSections.size()
            << ",output=" << expectedWildcardOutputSections.size()
            << ",segments=" << expectedWildcardSegments.size() << "\n";

  DMFX::DMFXContext::deleteDefaultContext();
  if (Failures != 0)
    return 1;
  std::cout << "Summary search probe passed\n";
  return 0;
}
