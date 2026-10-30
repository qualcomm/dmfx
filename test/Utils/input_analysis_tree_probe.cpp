// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QApplication>
#include <QByteArray>
#include <QFile>
#include <QIODevice>
#include <QString>
#include <QStringList>
#include <QTextStream>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>

#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/InputAnalysisWindow.h>
#include <dm/Widgets/MapTableView.h>

#include <cstdint>
#include <iostream>
#include <string>
#include <unordered_map>

using namespace DMFX;

namespace {

struct ExpectedInput {
  std::string name;
  std::string archive;
  uint64_t size = 0;
  uint64_t sections = 0;
  uint64_t symbols = 0;
};

QString readFileTrimmed(const QString &path, const std::string &what) {
  QFile file(path);
  EXPECT_TRUE(file.open(QIODevice::ReadOnly | QIODevice::Text)) << what;
  return QString::fromUtf8(file.readAll()).trimmed();
}

std::unordered_map<uint32_t, ExpectedInput>
readExpectedData(const QString &path) {
  std::unordered_map<uint32_t, ExpectedInput> expected;

  QFile file(path);
  EXPECT_TRUE(file.open(QIODevice::ReadOnly | QIODevice::Text))
      << "open expected data file";

  QTextStream stream(&file);
  while (!stream.atEnd()) {
    const QString line = stream.readLine().trimmed();
    if (line.isEmpty() || line.startsWith(QLatin1Char('#')))
      continue;

    const QStringList fields = line.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (fields.size() != 6)
      continue;

    ExpectedInput entry;
    const uint32_t inputID = fields[0].toUInt();
    entry.name = fields[1] == QStringLiteral("-") ? std::string()
                                                  : fields[1].toStdString();
    entry.archive = fields[2] == QStringLiteral("-") ? std::string()
                                                     : fields[2].toStdString();
    entry.size = fields[3].toULongLong();
    entry.sections = fields[4].toULongLong();
    entry.symbols = fields[5].toULongLong();
    expected[inputID] = entry;
  }

  return expected;
}

void checkInputDataCorrectness(
    MapData &mapData,
    const std::unordered_map<uint32_t, ExpectedInput> &expected) {
  const auto &inputs = mapData.getInputTableVector();

  std::unordered_map<uint32_t, uint64_t> sectionCounts;
  std::unordered_map<uint32_t, uint64_t> symbolCounts;
  for (const auto &inputSection : mapData.getInputAnalysisInputSectionVector())
    ++sectionCounts[inputSection.input_file_id];
  for (const auto &symbol : mapData.getInputAnalysisResolvedSymbolVector())
    ++symbolCounts[symbol.input_file_id];

  for (const auto &entry : expected) {
    const uint32_t inputID = entry.first;
    const std::string what = "input " + std::to_string(inputID);
    EXPECT_TRUE(inputID < inputs.size()) << (what + " in range");
    if (inputID >= inputs.size())
      continue;

    const auto &input = inputs[inputID];
    EXPECT_EQ(entry.second.name, mapData.getInputFileNameFromID(inputID))
        << (what + " name");
    EXPECT_EQ(entry.second.archive,
              mapData.getArchiveNameFromInputFileID(inputID))
        << (what + " archive");
    EXPECT_EQ(entry.second.size, input.input_file_size) << (what + " size");
    EXPECT_EQ(entry.second.sections, sectionCounts[inputID])
        << (what + " section count");
    EXPECT_EQ(entry.second.symbols, symbolCounts[inputID])
        << (what + " symbol count");
  }
}

void checkTreeStructureAndSelection(InputAnalysisWindow &window,
                                    const QString &expectedTree,
                                    const QString &clickPath,
                                    const std::string &expectedClickIDs,
                                    const QStringList &selectPaths,
                                    const std::string &expectedSelectIDs) {
  EXPECT_TRUE(window.validateWindow()) << "validateWindow";

  const QString actualTree = window.dumpInputTreeForTesting().trimmed();
  EXPECT_EQ(expectedTree.toStdString(), actualTree.toStdString())
      << "input tree structure";

  EXPECT_TRUE(window.clickInputTreePathForTesting(clickPath))
      << "click input tree path";
  EXPECT_EQ(expectedClickIDs,
            window.dumpSelectedInputIDsForTesting().toStdString())
      << "click selection ids";

  EXPECT_TRUE(window.selectInputTreePathsForTesting(selectPaths))
      << "select input tree paths";
  EXPECT_EQ(expectedSelectIDs,
            window.dumpSelectedInputIDsForTesting().toStdString())
      << "multi-select selection ids";

  EXPECT_FALSE(
      window.clickInputTreePathForTesting(QStringLiteral("/does/not/exist")))
      << "click missing path fails";
}

void checkSizeHeaders(InputAnalysisWindow &window) {
  const auto tables = window.findChildren<MapTableView *>();
  int sizeHeaderCount = 0;
  for (const auto *table : tables) {
    for (int column = 0; column < table->columnCount(); ++column) {
      const auto *header = table->horizontalHeaderItem(column);
      if (!header)
        continue;
      EXPECT_NE(QStringLiteral("Size"), header->text())
          << "Input Analysis has no unitless Size header";
      if (header->text().startsWith(QStringLiteral("Size (")) &&
          header->text().endsWith(QLatin1Char(')')))
        ++sizeHeaderCount;
    }
  }
  EXPECT_EQ(6, sizeHeaderCount)
      << "Input Analysis unit-labeled size header count";
}

void checkChartTitle(InputAnalysisWindow &window) {
  const auto charts = window.findChildren<QChartView *>();
  ASSERT_EQ(1, charts.size());
  const auto title = charts.front()->chart()->title();
  EXPECT_TRUE(title.startsWith(QStringLiteral("Input Size Summary (")));
  EXPECT_TRUE(title.endsWith(QStringLiteral("(Click to Update for Type)")));
  EXPECT_EQ(1, title.count(QStringLiteral("(Click to Update for Type)")));
}

} // namespace

TEST(InputAnalysisTree, DisplaysAndFiltersRecordedInputs) {
  const int argc = DMFXTest::argumentCount();
  char **argv = DMFXTest::arguments();
  if (argc != 8) {
    std::cerr << "usage: " << argv[0]
              << " <map-file> <expected-tree-file> <expected-data-file> "
                 "<click-path> <expected-click-ids> <select-paths (comma "
                 "separated)> <expected-select-ids>\n";
    FAIL() << "Invalid probe arguments";
  }

  const std::string mapFile = argv[1];
  const QString expectedTreeFile = QString::fromLocal8Bit(argv[2]);
  const QString expectedDataFile = QString::fromLocal8Bit(argv[3]);
  const QString clickPath = QString::fromLocal8Bit(argv[4]);
  const std::string expectedClickIDs = argv[5];
  const QString selectPathsArg = QString::fromLocal8Bit(argv[6]);
  const std::string expectedSelectIDs = argv[7];

  const QString expectedTree =
      readFileTrimmed(expectedTreeFile, "open expected tree file");
  const auto expectedData = readExpectedData(expectedDataFile);
  const QStringList selectPaths =
      selectPathsArg.split(QLatin1Char(','), Qt::SkipEmptyParts);

  MapConfig config;
  config.setMapFileName(mapFile);
  MapData mapData(&config);
  EXPECT_EQ(0, mapData.readBinaryMap()) << "readBinaryMap";

  checkInputDataCorrectness(mapData, expectedData);

  DMFXInfo dInfo;
  InputAnalysisWindow window(&config, &dInfo, &mapData, nullptr);
  checkChartTitle(window);
  checkTreeStructureAndSelection(window, expectedTree, clickPath,
                                 expectedClickIDs, selectPaths,
                                 expectedSelectIDs);
  checkSizeHeaders(window);
  checkChartTitle(window);

  DMFXContext::deleteDefaultContext();

  if (testing::Test::HasFailure())
    return;
  std::cout << "Input analysis tree probe passed\n";
}
