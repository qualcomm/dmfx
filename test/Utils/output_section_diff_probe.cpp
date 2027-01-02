// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QApplication>
#include <QComboBox>
#include <QHeaderView>
#include <QLabel>
#include <QMetaObject>
#include <QVBoxLayout>
#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>
#include <dm/Widgets/OutputSectionDiffTable.h>
#include <dm/Widgets/OutputSectionDiffTableData.h>

#include <algorithm>
#include <map>
#include <utility>

namespace {
using Entry = DMFX::OutputSectionDiffTableData::SectionEntry;

struct NumericValue {
  bool negative;
  uint64_t magnitude;

  bool operator<(const NumericValue &other) const {
    if (negative != other.negative)
      return negative;
    return negative ? magnitude > other.magnitude : magnitude < other.magnitude;
  }
};

NumericValue valueForColumn(const Entry &entry, int column) {
  if (column == 1)
    return {false, entry.old_section_size};
  if (column == 2)
    return {false, entry.new_section_size};
  const bool negative = entry.new_section_size < entry.old_section_size;
  return {negative, negative ? entry.old_section_size - entry.new_section_size
                             : entry.new_section_size - entry.old_section_size};
}

const Entry *entryForRow(DMFX::MapTableView *table, int row,
                         const std::map<uint64_t, const Entry *> &entries) {
  const auto *item = table->item(row, 0);
  EXPECT_NE(nullptr, item);
  if (!item)
    return nullptr;
  const auto found = entries.find(item->data(Qt::UserRole).toULongLong());
  EXPECT_NE(entries.end(), found);
  if (found == entries.end())
    return nullptr;
  EXPECT_EQ(QString::fromStdString(found->second->section_name), item->text());
  return found->second;
}

void checkSorting(DMFX::MapTableView *table, int column, Qt::SortOrder order,
                  const std::map<uint64_t, const Entry *> &entries) {
  EXPECT_EQ(column, table->horizontalHeader()->sortIndicatorSection());
  EXPECT_EQ(order, table->horizontalHeader()->sortIndicatorOrder());
  std::vector<NumericValue> values;
  for (int row = 0; row < table->rowCount(); ++row) {
    const auto *entry = entryForRow(table, row, entries);
    ASSERT_NE(nullptr, entry);
    values.push_back(valueForColumn(*entry, column));
  }
  EXPECT_TRUE(std::is_sorted(values.begin(), values.end(),
                             [order](const auto &first, const auto &second) {
                               return order == Qt::AscendingOrder
                                          ? first < second
                                          : second < first;
                             }));
}

void checkSymbols(
    DMFX::MapTableView *symbols,
    const std::vector<DMFX::OutputSectionDiffTableData::SymbolEntry>
        &expected) {
  ASSERT_EQ(expected.size(), static_cast<size_t>(symbols->rowCount()));
  for (size_t index = 0; index < expected.size(); ++index) {
    ASSERT_NE(nullptr, symbols->item(static_cast<int>(index), 1));
    EXPECT_EQ(QString::fromStdString(expected[index].symbol_name),
              symbols->item(static_cast<int>(index), 1)->text());
  }
}
} // namespace

TEST(OutputSectionDiff, SortsExactSizesAndKeepsSymbolDrilldownsAssociated) {
  ASSERT_EQ(3, DMFXTest::argumentCount());
  DMFX::MapConfig oldConfig;
  DMFX::MapConfig newConfig;
  oldConfig.setMapFileName(DMFXTest::arguments()[1]);
  newConfig.setMapFileName(DMFXTest::arguments()[2]);
  DMFX::MapData oldData(&oldConfig);
  DMFX::MapData newData(&newConfig);
  ASSERT_EQ(0, oldData.readBinaryMap());
  ASSERT_EQ(0, newData.readBinaryMap());
  DMFX::OutputSectionDiffTableData data(&oldData, &newData);
  ASSERT_TRUE(data.prepareOutputSectionDiffData());
  DMFX::OutputSectionDiffTable view(&oldData, &newData);
  const auto tables = view.findChildren<DMFX::MapTableView *>();
  ASSERT_EQ(2, tables.size());
  auto *sections = tables[0];
  auto *symbols = tables[1];
  EXPECT_EQ(nullptr, view.findChild<QComboBox *>());
  EXPECT_TRUE(view.findChildren<QLabel *>().isEmpty());
  ASSERT_EQ(2, view.layout()->count());
  EXPECT_EQ(sections, view.layout()->itemAt(0)->widget());
  EXPECT_EQ(symbols, view.layout()->itemAt(1)->widget());
  ASSERT_EQ(4, sections->columnCount());
  EXPECT_EQ(QStringLiteral("Section"),
            sections->horizontalHeaderItem(0)->text());
  for (const int column : {1, 2, 3}) {
    const QString label = sections->horizontalHeaderItem(column)->text();
    EXPECT_TRUE(label.startsWith(column == 1   ? QStringLiteral("Old Size")
                                 : column == 2 ? QStringLiteral("New Size")
                                               : QStringLiteral("Delta")));
  }
  ASSERT_TRUE(sections->isSortingEnabled());
  ASSERT_FALSE(symbols->isSortingEnabled());
  std::map<uint64_t, const Entry *> entries;
  for (const auto &entry : data.getSectionEntries())
    entries.emplace(entry.index, &entry);
  // The fixture's symbol_binding_flip symbol differs only by binding
  // (Global -> Weak) and must be reported as Modified in .text.
  {
    bool foundBindingFlip = false;
    for (const auto &entry : data.getSectionEntries()) {
      if (entry.section_name != ".text")
        continue;
      for (const auto &symbol : data.getSymbolsForSection(entry.index)) {
        if (symbol.symbol_name == "symbol_binding_flip" &&
            symbol.kind == DMFX::MapData::SymbolDiffKind::Modified)
          foundBindingFlip = true;
      }
    }
    EXPECT_TRUE(foundBindingFlip);
  }
  checkSorting(sections, 1, Qt::DescendingOrder, entries);
  ASSERT_NE(nullptr, entryForRow(sections, 0, entries));
  checkSymbols(symbols, data.getSymbolsForSection(
                            entryForRow(sections, 0, entries)->index));
  for (const int column : {1, 2, 3}) {
    for (const auto order : {Qt::AscendingOrder, Qt::DescendingOrder}) {
      ASSERT_TRUE(QMetaObject::invokeMethod(
          sections->horizontalHeader(), "sectionClicked", Qt::DirectConnection,
          Q_ARG(int, column)));
      QApplication::processEvents();
      checkSorting(sections, column, order, entries);
      const auto *selected =
          entryForRow(sections, sections->currentRow(), entries);
      ASSERT_NE(nullptr, selected);
      checkSymbols(symbols, data.getSymbolsForSection(selected->index));
      for (int row = 0; row < sections->rowCount(); ++row) {
        const auto *entry = entryForRow(sections, row, entries);
        ASSERT_NE(nullptr, entry);
        sections->selectRow(row);
        ASSERT_TRUE(QMetaObject::invokeMethod(sections, "cellClicked",
                                              Qt::DirectConnection,
                                              Q_ARG(int, row), Q_ARG(int, 0)));
        checkSymbols(symbols, data.getSymbolsForSection(entry->index));
      }
    }
  }
  view.refresh();
  ASSERT_EQ(4, sections->columnCount());
  checkSorting(sections, 1, Qt::DescendingOrder, entries);
  checkSymbols(symbols, data.getSymbolsForSection(
                            entryForRow(sections, 0, entries)->index));
}

TEST(OutputSectionDiff, EmptyTablesRemainSafeToSortAndRefresh) {
  DMFX::OutputSectionDiffTable view(nullptr, nullptr);
  const auto tables = view.findChildren<DMFX::MapTableView *>();
  ASSERT_EQ(2, tables.size());
  EXPECT_EQ(0, tables[0]->rowCount());
  EXPECT_EQ(0, tables[1]->rowCount());
  view.refresh();
  tables[0]->sortItems(3, Qt::DescendingOrder);
  EXPECT_EQ(0, tables[0]->rowCount());
}
