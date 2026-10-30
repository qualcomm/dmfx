#include <QApplication>
#include <QByteArray>
#include <QPieSlice>

#include <dm/Charts/SizeSummaryPieChartData.h>
#include <dm/Charts/SizeSummaryPieChartView.h>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

using namespace DMFX;

namespace {

int Failures = 0;

void expectTrue(bool value, const std::string &what) {
  if (value)
    return;
  std::cerr << "FAIL: " << what << "\n";
  ++Failures;
}

template <typename T, typename U>
void expectEqual(const T &actual, const U &expected, const std::string &what) {
  if (actual == expected)
    return;
  std::cerr << "FAIL: " << what << " expected " << expected << " got " << actual
            << "\n";
  ++Failures;
}

void expectNear(double actual, double expected, const std::string &what) {
  if (std::fabs(actual - expected) < 0.0001)
    return;
  std::cerr << "FAIL: " << what << " expected " << expected << " got " << actual
            << "\n";
  ++Failures;
}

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
    expectTrue(found != expected.end(), "generated map contains " + type);
    if (found != expected.end())
      expectTrue(found->second > 0, "generated map has non-zero " + type);
  }
}

void checkSizeSummaryMap(
    const SizeSummaryPieChartData &chartData,
    const std::unordered_map<std::string, uint64_t> &expected) {
  const auto actual = chartData.getSizeSummaryData();

  expectTrue(chartData.hasData(), "size summary data is populated");
  expectEqual(actual.size(), expected.size(), "size summary bucket count");

  for (const auto &entry : expected) {
    const auto found = actual.find(entry.first);
    expectTrue(found != actual.end(), "size summary contains " + entry.first);
    if (found != actual.end())
      expectEqual(found->second, entry.second,
                  "size summary value for " + entry.first);
  }

  expectTrue(actual.find("Ignore") == actual.end(),
             "size summary excludes ignored sections");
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
  expectTrue(series != nullptr, "size summary series exists");
  if (!series)
    return;

  for (const auto *slice : series->slices()) {
    const QString label = slice->label().section(':', 0, 0);
    actual[label.toStdString()] = slice->value();
  }

  expectEqual(actual.size(), expected.size(), "size summary slice count");
  for (const auto &entry : expected) {
    const auto found = actual.find(entry.first);
    expectTrue(found != actual.end(), "size summary slice for " + entry.first);
    if (found != actual.end())
      expectNear(found->second, entry.second,
                 "size summary slice value for " + entry.first);
  }
  expectTrue(actual.find("Debug") == actual.end(),
             "default size summary slices hide debug");
  expectTrue(actual.find("Ignore") == actual.end(),
             "size summary slices exclude ignored sections");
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

  MapConfig config;
  config.setMapFileName(argv[1]);
  MapData mapData(&config);
  expectEqual(mapData.readBinaryMap(), 0, "readBinaryMap");

  const auto expected = buildExpectedSizeSummaryMap(mapData);
  checkGeneratedMapCoverage(expected);

  SizeSummaryPieChartData chartData(&config, nullptr, &mapData);
  checkSizeSummaryMap(chartData, expected);

  SizeSummaryPieChartView view(&config, nullptr, &mapData, config.getOptions());
  DMFXContext context;
  expectTrue(view.prepareView(context), "prepare size summary view");
  expectTrue(view.verifyView(), "verify size summary view");
  checkPieSeriesValues(view, expected);

  if (Failures != 0)
    return 1;
  std::cout << "Size summary pie chart probe passed\n";
  return 0;
}
