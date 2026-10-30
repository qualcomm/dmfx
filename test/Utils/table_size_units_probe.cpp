// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QApplication>
#include <QByteArray>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QToolButton>

#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/DiffWindow.h>
#include <dm/Layout/ELFDiffWindow.h>
#include <dm/Support/Util.h>

#include <iostream>
#include <string>

TEST(TableSizeUnits, ScalesSizesAndRestoresColumns) {
  const int argc = DMFXTest::argumentCount();
  char **argv = DMFXTest::arguments();
  if (argc != 2) {
    std::cerr << "usage: " << argv[0] << " <map-file>\n";
    FAIL() << "Invalid probe arguments";
  }

  DMFX::MapConfig oldConfig;
  oldConfig.setMapFileName(argv[1]);
  DMFX::MapConfig newConfig;
  newConfig.setMapFileName(argv[1]);

  DMFX::MapData oldMapData(&oldConfig);
  DMFX::MapData newMapData(&newConfig);
  EXPECT_EQ(0, oldMapData.readBinaryMap()) << "read old map";
  EXPECT_EQ(0, newMapData.readBinaryMap()) << "read new map";

  DMFX::DMFXInfo dInfo;
  DMFX::DiffWindow diffWindow(&oldConfig, &newConfig, &dInfo, &oldMapData,
                              &newMapData);
  EXPECT_TRUE(diffWindow.validateWindow()) << "validate Diff window";
  EXPECT_NE(nullptr, diffWindow.findChild<QToolButton *>(
                         QStringLiteral("ColumnsToolButton")))
      << "find Diff Columns button";

  DMFX::ELFDiffWindow elfDiffWindow(&oldConfig, &newConfig, &dInfo, &oldMapData,
                                    &newMapData);
  EXPECT_NE(nullptr, elfDiffWindow.findChild<QToolButton *>(
                         QStringLiteral("ColumnsToolButton")))
      << "find ELF Diff Columns button";

  EXPECT_EQ(DMFX::Util::SizeUnit::KB, DMFX::Util::getSizeUnit({0, 1024, 1536}))
      << "select KB from smallest non-zero value";
  EXPECT_EQ(DMFX::Util::SizeUnit::MB,
            DMFX::Util::getSizeUnit({1024 * 1024, 3 * 1024 * 1024}))
      << "select MB from smallest non-zero value";
  EXPECT_EQ(DMFX::Util::SizeUnit::Bytes, DMFX::Util::getSizeUnit({0, 0}))
      << "all-zero values use Bytes";
  EXPECT_EQ(QStringLiteral("1.5"),
            DMFX::Util::formatSize(1536, DMFX::Util::SizeUnit::KB))
      << "format fractional KB value";
  EXPECT_EQ(QStringLiteral("+2"),
            DMFX::Util::formatSizeDelta(1024, 3072, DMFX::Util::SizeUnit::KB))
      << "format scaled size delta";
  EXPECT_EQ(QStringLiteral("1536 Bytes"), DMFX::Util::formatExactBytes(1536))
      << "format exact-byte tooltip";

  const QStringList unitlessSizeHeaders = {
      "Size",  "File Size", "Memory Size",  "Old Size",  "New Size",
      "Delta", "Padding",   "Padding Size", "Entry Size"};
  const QStringList sizeUnits = {"(Bytes)", "(KB)", "(MB)", "(GB)", "(TB)"};
  int unitHeaderCount = 0;
  int exactByteTooltipCount = 0;
  const auto tables = diffWindow.findChildren<QTableWidget *>();
  EXPECT_TRUE(tables.size() >= 4) << "find Diff tables";
  for (const auto *table : tables) {
    for (int column = 0; column < table->columnCount(); ++column) {
      const auto *header = table->horizontalHeaderItem(column);
      if (!header)
        continue;
      const QString text = header->text();
      EXPECT_FALSE(unitlessSizeHeaders.contains(text))
          << "Diff table has no unitless size header";
      bool hasSizeUnit = false;
      for (const QString &unit : sizeUnits)
        hasSizeUnit = hasSizeUnit || text.endsWith(unit);
      if (!hasSizeUnit)
        continue;
      ++unitHeaderCount;
      for (int row = 0; row < table->rowCount(); ++row) {
        const auto *item = table->item(row, column);
        if (item && item->toolTip().contains(QStringLiteral("Bytes")))
          ++exactByteTooltipCount;
      }
    }
  }
  EXPECT_EQ(13, unitHeaderCount) << "Diff unit-labeled header count";
  EXPECT_TRUE(exactByteTooltipCount > 0) << "Diff exact-byte tooltips";

  DMFX::DMFXContext::deleteDefaultContext();
  if (testing::Test::HasFailure())
    return;
  std::cout << "Table size units probe passed\n";
}
