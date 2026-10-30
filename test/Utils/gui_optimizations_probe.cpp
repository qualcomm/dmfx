// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QApplication>
#include <QHeaderView>
#include <QRegularExpression>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/SymbolsWindow.h>
#include <dm/Support/Util.h>
#include <dm/Widgets/InputSectionsTableData.h>
#include <dm/Widgets/MapTableView.h>
#include <dm/Widgets/MapTableWidgetItem.h>
#include <dm/Widgets/SegmentsDiffTableData.h>
#include <dm/Widgets/SegmentsTableData.h>
#include <dm/Widgets/SymbolsTableData.h>
#include <dm/Widgets/SymbolsTableView.h>

#include <algorithm>
#include <limits>
#include <unordered_map>

namespace {

bool referenceMatch(const QString &value, const QString &pattern,
                    DMFX::Util::SearchMatchMode mode,
                    Qt::CaseSensitivity sensitivity) {
  // Use Qt directly so parity checks do not share the optimized matcher code.
  if (pattern.isEmpty())
    return true;
  if (mode == DMFX::Util::Substring)
    return value.contains(pattern, sensitivity);
  const auto expression =
      mode == DMFX::Util::Wildcard
          ? QRegularExpression::fromWildcard(
                pattern, sensitivity,
                QRegularExpression::DefaultWildcardConversion)
          : QRegularExpression(pattern,
                               sensitivity == Qt::CaseInsensitive
                                   ? QRegularExpression::CaseInsensitiveOption
                                   : QRegularExpression::NoPatternOption);
  return expression.isValid() && expression.match(value).hasMatch();
}

} // namespace

TEST(InputPaths, NormalizesDisplayComponentsWithoutChangingRecordedPaths) {
  struct PathCase {
    QString archive;
    QString object;
    QString expected;
  };
  const PathCase cases[] = {
      {"", "", ""},
      {"", "./../../.", ""},
      {"", "../kernel//./thread.c.obj", "/kernel/thread.c.obj"},
      {"",
       "zephyr/CMakeFiles/offsets.dir/./arch/riscv/core/offsets/offsets.c.obj",
       "/zephyr/CMakeFiles/offsets.dir/arch/riscv/core/offsets/offsets.c.obj"},
      {"", "a/temp/../file.o", "/a/file.o"},
      {"", "a/../../b/file.o", "/b/file.o"},
      {"", "/../../a/./file.o", "/a/file.o"},
      {"", "./.hidden/..suffix/file.o", "/.hidden/..suffix/file.o"},
      {"", "..\\..\\dir\\.\\temp\\..\\file.o", "/dir/file.o"},
      {"", "C:\\..\\dir\\.\\temp\\..\\file.o", "/C:/dir/file.o"},
      {"../../../app/./temp/../libapp.a", "../temp/.././main.c.obj",
       "/app/libapp.a/main.c.obj"},
      {"app/libapp.a", "nested/../../main.c.obj", "/app/libapp.a/main.c.obj"},
      {"app/libapp.a", "/absolute/./path/main.c.obj",
       "/app/libapp.a/main.c.obj"},
      {"app/libapp.a", "C:\\absolute\\path\\main.c.obj",
       "/app/libapp.a/C:/absolute/path/main.c.obj"},
      {"../lib/./libnet.a", "", "/lib/libnet.a"},
  };
  for (const auto &path : cases) {
    const auto archive = path.archive;
    const auto object = path.object;
    EXPECT_EQ(path.expected, DMFX::Util::normalizedInputPath(archive, object))
        << "archive=" << archive.toStdString()
        << ", object=" << object.toStdString();
    EXPECT_EQ(path.archive, archive);
    EXPECT_EQ(path.object, object);
  }
}

TEST(GUIOptimizations, PreparedPatternsPreserveMatchingSemantics) {
  const QStringList values = {"",
                              "func_main",
                              "FUNC_MAIN",
                              ".text.input",
                              "archive/libmain.a",
                              "[broken",
                              "a\nb",
                              QString::fromUtf8("caf\xc3\xa9")};
  const QStringList patterns = {"",
                                "main",
                                "*main*",
                                "?unc_main",
                                "[abc]",
                                "[broken",
                                "^func.*$",
                                "*",
                                "?",
                                "a/b",
                                QString::fromUtf8("caf\xc3\xa9"),
                                "\\",
                                "("};
  for (auto mode :
       {DMFX::Util::Substring, DMFX::Util::Wildcard, DMFX::Util::Regex})
    for (auto sensitivity : {Qt::CaseSensitive, Qt::CaseInsensitive})
      for (const auto &pattern : patterns) {
        DMFX::Util::PatternMatcher matcher(pattern, mode, sensitivity);
        for (const auto &value : values) {
          const bool expected =
              referenceMatch(value, pattern, mode, sensitivity);
          EXPECT_EQ(expected, matcher.matches(value));
          EXPECT_EQ(expected, DMFX::Util::matchesPattern(value, pattern, mode,
                                                         sensitivity));
          EXPECT_EQ(expected, matcher.matches(value));
        }
      }
}

TEST(GUIOptimizations, PreparedPatternsPreserveTableColumnBounds) {
  DMFX::MapTableView table(nullptr);
  table.setRowCount(2);
  table.setColumnCount(3);
  table.setItem(0, 0, new QTableWidgetItem(".text.input"));
  table.setItem(0, 2, new QTableWidgetItem("func_main"));
  table.setItem(1, 1, new QTableWidgetItem(".data.input"));
  DMFX::Util::PatternMatcher matcher("*main*", DMFX::Util::Wildcard,
                                     Qt::CaseSensitive);
  EXPECT_TRUE(matcher.matchesRow(&table, 0));
  EXPECT_FALSE(matcher.matchesRow(&table, 0, 0, 1));
  EXPECT_TRUE(matcher.matchesRow(&table, 0, 2, 99));
  EXPECT_TRUE(matcher.matchesRow(&table, 0, -3, -1));
  EXPECT_FALSE(matcher.matchesRow(&table, 1));
  EXPECT_FALSE(matcher.matchesRow(&table, -1));
  EXPECT_FALSE(matcher.matchesRow(&table, 99));
  EXPECT_FALSE(matcher.matchesRow(&table, 0, 3, 2));
  EXPECT_FALSE(matcher.matchesRow(nullptr, 0));
  DMFX::Util::PatternMatcher empty("", DMFX::Util::Wildcard, Qt::CaseSensitive);
  EXPECT_TRUE(empty.matchesRow(&table, 0, 3, 2));
  EXPECT_FALSE(empty.matchesRow(nullptr, 0));
}

TEST(GUIOptimizations, RelationshipIndexesPreserveSourceOrder) {
  ASSERT_EQ(2, DMFXTest::argumentCount());
  DMFX::MapConfig config;
  config.setMapFileName(DMFXTest::arguments()[1]);
  DMFX::MapData data(&config);
  ASSERT_EQ(0, data.readBinaryMap());
  std::unordered_map<uint64_t, std::vector<uint64_t>> expectedSections;
  std::unordered_map<uint64_t, std::vector<uint64_t>> expectedSymbols;
  const auto &sections = data.getInputSectionVector();
  const auto &symbols = data.getResolvedSymbolVector();
  for (size_t index = 0; index < sections.size(); ++index)
    expectedSections[sections[index].linker_script_rule_id].push_back(index);
  for (size_t index = 0; index < symbols.size(); ++index)
    expectedSymbols[symbols[index].input_section_id].push_back(index);
  for (const auto &entry : expectedSections) {
    const auto &actual = data.getInputSectionIDsForRule(entry.first);
    EXPECT_EQ(entry.second, actual);
    EXPECT_EQ(&actual, &data.getInputSectionIDsForRule(entry.first));
  }
  for (const auto &entry : expectedSymbols) {
    const auto &actual = data.getSymbolIDsForInputSection(entry.first);
    EXPECT_EQ(entry.second, actual);
    EXPECT_EQ(&actual, &data.getSymbolIDsForInputSection(entry.first));
  }
  const uint64_t missing = std::numeric_limits<uint64_t>::max();
  EXPECT_TRUE(data.getInputSectionIDsForRule(missing).empty());
  EXPECT_TRUE(data.getSymbolIDsForInputSection(missing).empty());
  DMFX::MapConfig emptyConfig;
  DMFX::MapData empty(&emptyConfig);
  EXPECT_TRUE(empty.getInputSectionIDsForRule(0).empty());
  EXPECT_TRUE(empty.getSymbolIDsForInputSection(0).empty());
}

TEST(GUIOptimizations, PresentersReuseRowsWithoutChangingResults) {
  ASSERT_EQ(2, DMFXTest::argumentCount());
  DMFX::MapConfig config;
  config.setMapFileName(DMFXTest::arguments()[1]);
  DMFX::MapData data(&config);
  ASSERT_EQ(0, data.readBinaryMap());
  DMFX::SymbolsTableData symbols(&config, nullptr, &data);
  DMFX::InputSectionsTableData sections(&config, nullptr, &data);
  DMFX::SegmentsTableData segments(&config, nullptr, &data);
  ASSERT_TRUE(symbols.prepareSymbolsData());
  ASSERT_TRUE(sections.prepareInputSectionsData());
  ASSERT_TRUE(segments.prepareSegmentsData());
  const auto *symbolRows = symbols.getRows().data();
  const auto *sectionRows = sections.getRows().data();
  const auto *segmentRows = segments.getRows().data();
  const auto symbolName = symbols.getRows().front().name;
  const auto sectionName = sections.getRows().front().inputSection;
  const auto segmentName = segments.getRows().front().name;
  for (int repeat = 0; repeat < 3; ++repeat) {
    EXPECT_TRUE(symbols.prepareSymbolsData());
    EXPECT_TRUE(sections.prepareInputSectionsData());
    EXPECT_TRUE(segments.prepareSegmentsData());
    EXPECT_EQ(symbolRows, symbols.getRows().data());
    EXPECT_EQ(sectionRows, sections.getRows().data());
    EXPECT_EQ(segmentRows, segments.getRows().data());
    EXPECT_EQ(symbolName, symbols.getRows().front().name);
    EXPECT_EQ(sectionName, sections.getRows().front().inputSection);
    EXPECT_EQ(segmentName, segments.getRows().front().name);
  }
  DMFX::SymbolsTableData unavailable(nullptr, nullptr, nullptr);
  EXPECT_FALSE(unavailable.prepareSymbolsData());
  EXPECT_FALSE(unavailable.prepareSymbolsData());
}

TEST(GUIOptimizations, SegmentDiffMatchingPreservesRowsAndIndices) {
  ASSERT_EQ(2, DMFXTest::argumentCount());
  DMFX::MapConfig config;
  config.setMapFileName(DMFXTest::arguments()[1]);
  DMFX::MapData data(&config);
  ASSERT_EQ(0, data.readBinaryMap());
  const auto &segments = data.getSegmentVector();
  DMFX::SegmentsDiffTableData matched(&data, &data);
  for (int repeat = 0; repeat < 2; ++repeat) {
    EXPECT_EQ(!segments.empty(), matched.prepareSegmentsDiffData());
    ASSERT_EQ(segments.size(), matched.getEntries().size());
    for (size_t index = 0; index < segments.size(); ++index) {
      const auto &entry = matched.getEntries()[index];
      EXPECT_TRUE(entry.hasOld);
      EXPECT_TRUE(entry.hasNew);
      EXPECT_EQ(index, entry.oldIndex);
      EXPECT_EQ(index, entry.newIndex);
      EXPECT_EQ(entry.name.oldValue, entry.name.newValue);
      EXPECT_EQ(entry.type.oldValue, entry.type.newValue);
      EXPECT_EQ(segments[index].virtual_address, entry.virtualAddress.newValue);
      EXPECT_EQ(segments[index].physical_address,
                entry.physicalAddress.newValue);
      EXPECT_EQ(segments[index].segment_memory_size, entry.memorySize.newValue);
    }
  }
  DMFX::SegmentsDiffTableData removed(&data, nullptr);
  EXPECT_EQ(!segments.empty(), removed.prepareSegmentsDiffData());
  ASSERT_EQ(segments.size(), removed.getEntries().size());
  DMFX::SegmentsDiffTableData added(nullptr, &data);
  EXPECT_EQ(!segments.empty(), added.prepareSegmentsDiffData());
  ASSERT_EQ(segments.size(), added.getEntries().size());
  for (size_t index = 0; index < segments.size(); ++index) {
    EXPECT_TRUE(removed.getEntries()[index].hasOld);
    EXPECT_FALSE(removed.getEntries()[index].hasNew);
    EXPECT_EQ(index, removed.getEntries()[index].oldIndex);
    EXPECT_FALSE(added.getEntries()[index].hasOld);
    EXPECT_TRUE(added.getEntries()[index].hasNew);
    EXPECT_EQ(index, added.getEntries()[index].newIndex);
  }
  DMFX::SegmentsDiffTableData empty(nullptr, nullptr);
  EXPECT_FALSE(empty.prepareSegmentsDiffData());
  EXPECT_TRUE(empty.getEntries().empty());
}

TEST(GUIOptimizations, ScopedOutputSymbolsPreserveRowsAndNavigation) {
  ASSERT_EQ(2, DMFXTest::argumentCount());
  DMFX::MapConfig config;
  const QString filename = QString::fromLocal8Bit(DMFXTest::arguments()[1]);
  if (filename.endsWith(QStringLiteral(".o")))
    config.setELFFileName(DMFXTest::arguments()[1]);
  else
    config.setMapFileName(DMFXTest::arguments()[1]);
  DMFX::MapData data(&config);
  ASSERT_EQ(0, data.readBinaryMap());
  DMFX::SymbolsTableData presenter(&config, nullptr, &data);
  ASSERT_TRUE(presenter.prepareSymbolsData());
  std::vector<uint64_t> outputs;
  for (const auto &row : presenter.getRows())
    if (std::find(outputs.begin(), outputs.end(), row.outputSectionID) ==
        outputs.end())
      outputs.push_back(row.outputSectionID);
  ASSERT_FALSE(outputs.empty());
  std::unordered_map<uint64_t, std::vector<size_t>> expectedIndices;
  for (size_t index = 0; index < presenter.getRows().size(); ++index)
    expectedIndices[presenter.getRows()[index].outputSectionID].push_back(
        index);
  for (const auto &entry : expectedIndices)
    EXPECT_EQ(entry.second,
              presenter.getRowIndicesForOutputSection(entry.first));

  DMFX::SymbolsWindow full(&config, nullptr, &data);
  DMFX::SymbolsWindow scoped(&config, nullptr, &data, nullptr, outputs.front());
  auto *fullTable = full.getSymbolsTableView();
  auto *scopedTable = scoped.getSymbolsTableView();
  ASSERT_NE(nullptr, fullTable);
  ASSERT_NE(nullptr, scopedTable);
  auto compare = [&]() {
    std::vector<int> visible;
    for (int row = 0; row < fullTable->rowCount(); ++row)
      if (!fullTable->isRowHidden(row))
        visible.push_back(row);
    ASSERT_EQ(visible.size(), static_cast<size_t>(scopedTable->rowCount()));
    ASSERT_EQ(fullTable->columnCount(), scopedTable->columnCount());
    for (int column = 0; column < fullTable->columnCount(); ++column)
      EXPECT_EQ(fullTable->horizontalHeaderItem(column)->text(),
                scopedTable->horizontalHeaderItem(column)->text());
    for (int row = 0; row < scopedTable->rowCount(); ++row) {
      EXPECT_FALSE(scopedTable->isRowHidden(row));
      for (int column = 0; column < fullTable->columnCount(); ++column) {
        auto *expected = fullTable->item(visible[row], column);
        auto *actual = scopedTable->item(row, column);
        ASSERT_NE(nullptr, expected);
        ASSERT_NE(nullptr, actual);
        EXPECT_EQ(expected->text(), actual->text());
        EXPECT_EQ(expected->toolTip(), actual->toolTip());
        auto *expectedItem = dynamic_cast<DMFX::MapTableWidgetItem *>(expected);
        auto *actualItem = dynamic_cast<DMFX::MapTableWidgetItem *>(actual);
        ASSERT_NE(nullptr, expectedItem);
        ASSERT_NE(nullptr, actualItem);
        EXPECT_EQ(expectedItem->getTableDataID(), actualItem->getTableDataID());
      }
    }
  };
  for (size_t index = 0; index < std::min<size_t>(8, outputs.size()); ++index) {
    EXPECT_EQ(fullTable->showSymbolsForOutputSection(outputs[index]),
              scopedTable->showSymbolsForOutputSection(outputs[index]));
    compare();
    auto *firstItem = scopedTable->item(0, 0);
    scopedTable->showSymbolsForOutputSection(outputs[index]);
    EXPECT_EQ(firstItem, scopedTable->item(0, 0));
  }
  auto *control =
      dynamic_cast<DMFX::SymbolsTableControl *>(scopedTable->getControl());
  ASSERT_NE(nullptr, control);
  uint64_t clickedID = std::numeric_limits<uint64_t>::max();
  QObject::connect(control, &DMFX::SymbolsTableControl::showSymbolDetails,
                   scopedTable, [&](uint64_t id) { clickedID = id; });
  auto *clickedItem =
      dynamic_cast<DMFX::MapTableWidgetItem *>(scopedTable->item(0, 0));
  ASSERT_NE(nullptr, clickedItem);
  scopedTable->handleSymbolCellClick(0, 0);
  EXPECT_EQ(clickedItem->getTableDataID(), clickedID);
  fullTable->showSymbolsForOutputSection(outputs.front());
  scopedTable->showSymbolsForOutputSection(outputs.front());
  scopedTable->hideColumnByLogicalIndex(8);
  for (auto *table : {fullTable, scopedTable})
    QMetaObject::invokeMethod(table->horizontalHeader(), "sectionClicked",
                              Qt::DirectConnection, Q_ARG(int, 0));
  QApplication::processEvents();
  fullTable->showSymbolsForOutputSection(outputs.back());
  scopedTable->showSymbolsForOutputSection(outputs.back());
  EXPECT_TRUE(scopedTable->isColumnHidden(8));
  compare();
  for (auto *table : {fullTable, scopedTable})
    QMetaObject::invokeMethod(table->horizontalHeader(), "sectionClicked",
                              Qt::DirectConnection, Q_ARG(int, 0));
  QApplication::processEvents();
  compare();
  const uint64_t missing = std::numeric_limits<uint64_t>::max() - 1;
  EXPECT_FALSE(fullTable->showSymbolsForOutputSection(missing));
  EXPECT_FALSE(scopedTable->showSymbolsForOutputSection(missing));
  compare();
  scopedTable->setUpdatesEnabled(false);
  scopedTable->showSymbolsForOutputSection(outputs.front());
  EXPECT_FALSE(scopedTable->updatesEnabled());
  scopedTable->setUpdatesEnabled(true);
  scopedTable->refreshView({});
  fullTable->prepareView(DMFX::DMFXContext::defaultContext());
  fullTable->showSymbolsForOutputSection(outputs.front());
  compare();
  scoped.showAllSymbols();
  EXPECT_TRUE(scopedTable->isColumnHidden(8));
  EXPECT_EQ(presenter.getRows().size(),
            static_cast<size_t>(scopedTable->rowCount()));
  fullTable->prepareAllSymbols(DMFX::DMFXContext::defaultContext());
  compare();
  DMFX::SymbolsWindow inputTransition(&config, nullptr, &data, nullptr,
                                      outputs.front());
  auto *transitionTable = inputTransition.getSymbolsTableView();
  const auto inputID = presenter.getRows().front().inputSectionID;
  EXPECT_EQ(fullTable->showSymbolsForInputSection(inputID),
            transitionTable->showSymbolsForInputSection(inputID));
  EXPECT_EQ(fullTable->dumpSymbolsForTesting(),
            transitionTable->dumpSymbolsForTesting());
  for (int row = 0; row < fullTable->rowCount(); ++row)
    EXPECT_EQ(fullTable->isRowHidden(row), transitionTable->isRowHidden(row));
}
