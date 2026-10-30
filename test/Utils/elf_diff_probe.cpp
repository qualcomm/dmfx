// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QColor>
#include <QTabWidget>
#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>
#include <dm/Widgets/ELFDiffTable.h>
#include <dm/Widgets/ELFDiffTableData.h>
#include <dm/Widgets/MapTableView.h>

TEST(ELFDiff, TypeAndFlagsHideNumericSuffixesWithoutHidingChanges) {
  ASSERT_TRUE(DMFXTest::argumentCount() == 3 || DMFXTest::argumentCount() == 4);
  if (DMFXTest::argumentCount() == 4)
    ASSERT_EQ(std::string("--expect-hidden-changes"), DMFXTest::arguments()[3]);
  DMFX::MapConfig oldConfig;
  DMFX::MapConfig newConfig;
  oldConfig.setELFFileName(DMFXTest::arguments()[1]);
  newConfig.setELFFileName(DMFXTest::arguments()[2]);
  DMFX::MapData oldData(&oldConfig);
  DMFX::MapData newData(&newConfig);
  ASSERT_EQ(0, oldData.readBinaryMap());
  ASSERT_EQ(0, newData.readBinaryMap());
  DMFX::ELFDiffTableData data(&oldData, &newData);
  ASSERT_TRUE(data.prepareELFDiffData());
  DMFX::ELFDiffTable view(&oldData, &newData);
  auto *tabs = view.findChild<QTabWidget *>();
  ASSERT_NE(nullptr, tabs);
  ASSERT_EQ(3, tabs->count());
  const DMFX::ELFDiffTableData::Category categories[] = {
      DMFX::ELFDiffTableData::Category::OutputSections,
      DMFX::ELFDiffTableData::Category::ProgramHeaders,
      DMFX::ELFDiffTableData::Category::Symbols};
  int hiddenSuffixes = 0;
  int hiddenNumericChanges = 0;
  int unchangedBindings = 0;
  for (int tabIndex = 0; tabIndex < tabs->count(); ++tabIndex) {
    tabs->setCurrentIndex(tabIndex);
    auto *table = qobject_cast<DMFX::MapTableView *>(tabs->widget(tabIndex));
    ASSERT_NE(nullptr, table);
    const auto &entries = data.getEntries(categories[tabIndex]);
    ASSERT_EQ(entries.size(), static_cast<size_t>(table->rowCount()));
    int namedFields = 0;
    for (size_t row = 0; row < entries.size(); ++row) {
      const auto &entry = entries[row];
      auto *oldItem = table->item(static_cast<int>(row), 2);
      auto *newItem = table->item(static_cast<int>(row), 3);
      ASSERT_NE(nullptr, oldItem);
      ASSERT_NE(nullptr, newItem);
      if (entry.field == "Binding") {
        EXPECT_EQ(QString::fromStdString(entry.oldValue), oldItem->text());
        EXPECT_EQ(QString::fromStdString(entry.newValue), newItem->text());
        ++unchangedBindings;
      }
      if (entry.field != "Type" && entry.field != "Flags")
        continue;
      ++namedFields;
      for (int side = 0; side < 2; ++side) {
        QString expected =
            QString::fromStdString(side == 0 ? entry.oldValue : entry.newValue);
        const auto number =
            side == 0 ? entry.oldNumericValue : entry.newNumericValue;
        const QString suffix = QStringLiteral(" (%1)").arg(number);
        if (expected.endsWith(suffix)) {
          expected.chop(suffix.size());
          ++hiddenSuffixes;
        }
        const auto *item = side == 0 ? oldItem : newItem;
        EXPECT_EQ(expected, item->text());
        EXPECT_EQ(expected, item->toolTip());
      }
      if (entry.oldNumericValue != entry.newNumericValue) {
        EXPECT_TRUE(entry.changed);
        EXPECT_EQ(QColor(255, 213, 79), oldItem->foreground().color());
        EXPECT_EQ(QColor(255, 213, 79), newItem->foreground().color());
        if (oldItem->text() == newItem->text())
          ++hiddenNumericChanges;
      } else {
        EXPECT_EQ(entry.oldValue != entry.newValue, entry.changed);
      }
    }
    EXPECT_GT(namedFields, 0);
  }
  EXPECT_GT(hiddenSuffixes, 0);
  EXPECT_GT(unchangedBindings, 0);
  if (DMFXTest::argumentCount() == 4)
    EXPECT_GE(hiddenNumericChanges, 3);
}
