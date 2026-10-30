// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QApplication>
#include <QBrush>
#include <QByteArray>
#include <QCheckBox>
#include <QPieSlice>

#include <dm/Charts/SizeSummaryPieChartData.h>
#include <dm/Charts/SizeSummaryPieChartView.h>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

using namespace DMFX;

namespace {

std::unordered_map<std::string, uint64_t>
buildExpectedSizeSummaryMap(const MapData &mapData) {
  std::unordered_map<std::string, uint64_t> expected;
  for (const auto &entry : mapData.getOutputSectionSizeTotalsByType()) {
    if (entry.second == 0)
      continue;

    const std::string sectionType = mapData.getSectionTypeString(entry.first);
    if (sectionType == "Ignore")
      continue;

    expected[sectionType] += entry.second;
  }
  return expected;
}

void checkGeneratedMapCoverage(
    const std::unordered_map<std::string, uint64_t> &expected) {
  const std::vector<std::string> requiredTypes{"Code",  "Data", "Read Only",
                                               "Debug", "BSS",  "No Alloc"};
  for (const auto &type : requiredTypes) {
    const auto found = expected.find(type);
    EXPECT_NE(expected.end(), found) << ("generated map contains " + type);
    if (found != expected.end())
      EXPECT_TRUE(found->second > 0) << ("generated map has non-zero " + type);
  }
}

void checkSizeSummaryMap(
    const SizeSummaryPieChartData &chartData,
    const std::unordered_map<std::string, uint64_t> &expected) {
  const auto actual = chartData.getSizeSummaryData();

  EXPECT_TRUE(chartData.hasData()) << "size summary data is populated";
  EXPECT_EQ(expected.size(), actual.size()) << "size summary bucket count";

  for (const auto &entry : expected) {
    const auto found = actual.find(entry.first);
    EXPECT_NE(actual.end(), found) << ("size summary contains " + entry.first);
    if (found != actual.end())
      EXPECT_EQ(entry.second, found->second)
          << ("size summary value for " + entry.first);
  }

  EXPECT_EQ(actual.end(), actual.find("Ignore"))
      << "size summary excludes ignored sections";
}

void checkPieSeriesValues(
    const SizeSummaryPieChartView &view,
    const std::unordered_map<std::string, uint64_t> &expectedSummary) {
  std::unordered_map<std::string, double> expected;
  for (const auto &entry : expectedSummary) {
    if (entry.first == "Debug")
      continue;
    expected[entry.first] = static_cast<double>(entry.second);
  }
  std::unordered_map<std::string, double> actual;

  const auto *series = view.getSeries();
  EXPECT_NE(nullptr, series) << "size summary series exists";
  if (!series)
    return;

  const std::unordered_map<std::string, std::string> colors{
      {"Code", "#75fa61"},      {"Data", "#3282f6"},     {"BSS", "#ee8af8"},
      {"Read Only", "#fffd55"}, {"No Alloc", "#ff6e81"}, {"Debug", "#808080"}};
  for (auto *slice : series->slices()) {
    EXPECT_EQ(std::string("#000000"),
              slice->labelBrush().color().name().toStdString())
        << "summary pie slice labels are black";
    const QString label = slice->label().section(':', 0, 0);
    actual[label.toStdString()] = slice->value();
    EXPECT_EQ(colors.at(label.toStdString()),
              slice->color().name().toStdString())
        << ("size summary slice color for " + label.toStdString());
  }

  EXPECT_EQ(expected.size(), actual.size()) << "size summary slice count";
  for (const auto &entry : expected) {
    const auto found = actual.find(entry.first);
    EXPECT_NE(actual.end(), found) << ("size summary slice for " + entry.first);
    if (found != actual.end())
      EXPECT_NEAR(found->second, entry.second, 0.0001)
          << ("size summary slice value for " + entry.first);
  }
  EXPECT_EQ(actual.end(), actual.find("Debug"))
      << "default size summary slices hide debug";
  EXPECT_EQ(actual.end(), actual.find("Ignore"))
      << "size summary slices exclude ignored sections";
}

} // namespace

class SizeSummary : public testing::Test {
protected:
  void SetUp() override {
    ASSERT_EQ(2, DMFXTest::argumentCount()) << "Expected <map-file>";
    config.setMapFileName(DMFXTest::arguments()[1]);
    mapData = std::make_unique<MapData>(&config);
    ASSERT_EQ(0, mapData->readBinaryMap());
    expected = buildExpectedSizeSummaryMap(*mapData);
    checkGeneratedMapCoverage(expected);
    ASSERT_FALSE(HasFailure());
  }

  MapConfig config;
  std::unique_ptr<MapData> mapData;
  std::unordered_map<std::string, uint64_t> expected;
};

TEST_F(SizeSummary, SectionTotals) {
  SizeSummaryPieChartData chartData(&config, nullptr, mapData.get());
  checkSizeSummaryMap(chartData, expected);
}

TEST_F(SizeSummary, DefaultSlicesAndColors) {
  SizeSummaryPieChartView view(&config, nullptr, mapData.get(),
                               config.getOptions());
  DMFXContext context;
  ASSERT_TRUE(view.prepareView(context));
  ASSERT_TRUE(view.verifyView());
  checkPieSeriesValues(view, expected);
}

TEST_F(SizeSummary, DebugToggle) {
  SizeSummaryPieChartView view(&config, nullptr, mapData.get(),
                               config.getOptions());
  DMFXContext context;
  ASSERT_TRUE(view.prepareView(context));
  for (auto *checkbox : view.getView()->findChildren<QCheckBox *>()) {
    if (checkbox->text() == "Debug")
      checkbox->setChecked(true);
  }
  EXPECT_TRUE(view.prepareView(context))
      << "prepare size summary view with debug";
  bool foundDebug = false;
  for (auto *slice : view.getSeries()->slices()) {
    EXPECT_EQ(std::string("#000000"),
              slice->labelBrush().color().name().toStdString())
        << "summary pie labels stay black after refresh";
    if (slice->property("sectionTypeName").toString() == "Debug") {
      foundDebug = true;
      EXPECT_EQ(std::string("#808080"), slice->color().name().toStdString())
          << "debug slice color";
    }
  }
  EXPECT_TRUE(foundDebug) << "debug slice is visible when enabled";

  ASSERT_FALSE(HasFailure());
  std::cout << "Size summary pie chart probe passed\n";
}
