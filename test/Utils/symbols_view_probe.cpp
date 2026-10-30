// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QAction>
#include <QApplication>
#include <QByteArray>
#include <QTableWidgetItem>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Layout/SymbolsWindow.h>
#include <dm/Widgets/SymbolsTableView.h>

#include <iostream>
#include <limits>
#include <string>

namespace {
std::string cellText(const QTableWidget *table, int row, int column) {
  const QTableWidgetItem *item = table->item(row, column);
  if (!item)
    return {};
  return item->text().toStdString();
}

bool isSizeHeader(const QString &text, const QString &label) {
  return QStringList{label + " (Bytes)", label + " (KB)", label + " (MB)",
                     label + " (GB)", label + " (TB)"}
      .contains(text);
}

uint64_t exactByteValue(const QTableWidgetItem *item) {
  if (!item)
    return std::numeric_limits<uint64_t>::max();
  QString text = item->toolTip();
  text.remove(QStringLiteral(" Bytes"));
  text.remove(QLatin1Char(','));
  bool ok = false;
  const uint64_t value = text.toULongLong(&ok);
  return ok ? value : std::numeric_limits<uint64_t>::max();
}

QAction *findSymbolsAction(QWidget &window) {
  for (QAction *action : window.findChildren<QAction *>()) {
    QString actionText = action->text();
    actionText.remove(QLatin1Char('&'));
    if (action->objectName() == QStringLiteral("SymbolsAction") ||
        actionText == QStringLiteral("Symbols"))
      return action;
  }
  return nullptr;
}
} // namespace

TEST(SymbolsView, DisplaysSortedSymbolMetadata) {
  const int argc = DMFXTest::argumentCount();
  char **argv = DMFXTest::arguments();
  if (argc != 10) {
    std::cerr << "usage: " << argv[0]
              << " <input-file> <expected-row-count> <expected-first-name> "
                 "<expected-first-size> <expected-first-value> "
                 "<expected-first-type> <expected-first-section> "
                 "<expected-first-input-file> <expected-first-archive>\n";
    FAIL() << "Invalid probe arguments";
  }

  DMFX::MapConfig config;
  config.setMapFileName(argv[1]);
  DMFX::MapData mapData(&config);
  EXPECT_EQ(0, mapData.readBinaryMap()) << "readBinaryMap";

  DMFX::DMFXInfo dInfo;
  DMFX::SummaryWindow summaryWindow(&config, &dInfo, &mapData, {}, nullptr);
  QAction *symbolsAction = findSymbolsAction(summaryWindow);
  EXPECT_NE(nullptr, symbolsAction) << "find Symbols toolbar action";
  if (symbolsAction) {
    std::cout << "Summary Symbols toolbar action found\n";
    symbolsAction->trigger();
  }

  DMFX::SymbolsWindow *symbolsWindow =
      summaryWindow.getSymbolsWindowForTesting();
  EXPECT_NE(nullptr, symbolsWindow) << "symbols window launched";
  if (!symbolsWindow)
    FAIL() << "Cannot continue this scenario";

  EXPECT_TRUE(symbolsWindow->validateWindow()) << "validate symbols window";
  DMFX::SymbolsTableView *table = symbolsWindow->getSymbolsTableView();
  EXPECT_NE(nullptr, table) << "symbols table exists";
  if (!table)
    FAIL() << "Cannot continue this scenario";

  const int expectedRowCount = QString::fromLocal8Bit(argv[2]).toInt();
  EXPECT_EQ(expectedRowCount, table->rowCount()) << "symbol row count";
  EXPECT_EQ(9, table->columnCount()) << "symbol column count";
  EXPECT_TRUE(isSizeHeader(table->horizontalHeaderItem(1)->text(), "Size"))
      << "symbol size header";
  EXPECT_EQ(argv[3], cellText(table, 0, 0)) << "largest symbol name";
  EXPECT_EQ(QString::fromLocal8Bit(argv[4]).toULongLong(),
            exactByteValue(table->item(0, 1)))
      << "largest symbol size";
  EXPECT_EQ(argv[5], cellText(table, 0, 2)) << "largest symbol value";
  EXPECT_EQ(argv[6], cellText(table, 0, 3)) << "largest symbol type";
  EXPECT_EQ(argv[7], cellText(table, 0, 5)) << "largest symbol section";
  EXPECT_EQ(argv[8], cellText(table, 0, 7)) << "largest symbol input file";
  EXPECT_EQ(argv[9], cellText(table, 0, 8)) << "largest symbol archive";

  for (int column = 0; column < table->columnCount(); ++column) {
    const auto *header = table->horizontalHeaderItem(column);
    const std::string headerText = header ? header->text().toStdString() : "";
    EXPECT_TRUE(headerText != "Segment" && headerText != "Segment Name")
        << "symbols table has no segment column";
  }

  uint64_t previousSize = std::numeric_limits<uint64_t>::max();
  for (int row = 0; row < table->rowCount(); ++row) {
    const uint64_t size = exactByteValue(table->item(row, 1));
    EXPECT_NE(std::numeric_limits<uint64_t>::max(), size)
        << "parse symbol size";
    EXPECT_TRUE(size <= previousSize) << "symbols sorted by descending size";
    previousSize = size;
  }

  std::cout << "Symbol row count: " << table->rowCount() << "\n";
  std::cout << "Symbol rows:\n";
  std::cout << symbolsWindow->dumpSymbolsForTesting().toStdString();

  DMFX::DMFXContext::deleteDefaultContext();
  if (testing::Test::HasFailure())
    return;

  std::cout << "Symbols view probe passed\n";
}
