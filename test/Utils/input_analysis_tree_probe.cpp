#include <QApplication>
#include <QByteArray>
#include <QFile>
#include <QIODevice>
#include <QString>
#include <QStringList>
#include <QTextStream>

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

struct ExpectedInput {
  std::string name;
  std::string archive;
  uint64_t size = 0;
  uint64_t sections = 0;
  uint64_t symbols = 0;
};

QString readFileTrimmed(const QString &path, const std::string &what) {
  QFile file(path);
  expectTrue(file.open(QIODevice::ReadOnly | QIODevice::Text), what);
  return QString::fromUtf8(file.readAll()).trimmed();
}

std::unordered_map<uint32_t, ExpectedInput>
readExpectedData(const QString &path) {
  std::unordered_map<uint32_t, ExpectedInput> expected;

  QFile file(path);
  expectTrue(file.open(QIODevice::ReadOnly | QIODevice::Text),
             "open expected data file");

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
    expectTrue(inputID < inputs.size(), what + " in range");
    if (inputID >= inputs.size())
      continue;

    const auto &input = inputs[inputID];
    expectEqual(mapData.getInputFileNameFromID(inputID), entry.second.name,
                what + " name");
    expectEqual(mapData.getArchiveNameFromInputFileID(inputID),
                entry.second.archive, what + " archive");
    expectEqual(input.input_file_size, entry.second.size, what + " size");
    expectEqual(sectionCounts[inputID], entry.second.sections,
                what + " section count");
    expectEqual(symbolCounts[inputID], entry.second.symbols,
                what + " symbol count");
  }
}

void checkTreeStructureAndSelection(InputAnalysisWindow &window,
                                    const QString &expectedTree,
                                    const QString &clickPath,
                                    const std::string &expectedClickIDs,
                                    const QStringList &selectPaths,
                                    const std::string &expectedSelectIDs) {
  expectTrue(window.validateWindow(), "validateWindow");

  const QString actualTree = window.dumpInputTreeForTesting().trimmed();
  expectEqual(actualTree.toStdString(), expectedTree.toStdString(),
              "input tree structure");

  expectTrue(window.clickInputTreePathForTesting(clickPath),
             "click input tree path");
  expectEqual(window.dumpSelectedInputIDsForTesting().toStdString(),
              expectedClickIDs, "click selection ids");

  expectTrue(window.selectInputTreePathsForTesting(selectPaths),
             "select input tree paths");
  expectEqual(window.dumpSelectedInputIDsForTesting().toStdString(),
              expectedSelectIDs, "multi-select selection ids");

  expectTrue(
      !window.clickInputTreePathForTesting(QStringLiteral("/does/not/exist")),
      "click missing path fails");
}

void checkSizeHeaders(InputAnalysisWindow &window) {
  const auto tables = window.findChildren<MapTableView *>();
  int sizeHeaderCount = 0;
  for (const auto *table : tables) {
    for (int column = 0; column < table->columnCount(); ++column) {
      const auto *header = table->horizontalHeaderItem(column);
      if (!header)
        continue;
      expectTrue(header->text() != QStringLiteral("Size"),
                 "Input Analysis has no unitless Size header");
      if (header->text().startsWith(QStringLiteral("Size (")) &&
          header->text().endsWith(QLatin1Char(')')))
        ++sizeHeaderCount;
    }
  }
  expectEqual(sizeHeaderCount, 6,
              "Input Analysis unit-labeled size header count");
}

} // namespace

int main(int argc, char **argv) {
  if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
  QApplication app(argc, argv);

  if (argc != 8) {
    std::cerr << "usage: " << argv[0]
              << " <map-file> <expected-tree-file> <expected-data-file> "
                 "<click-path> <expected-click-ids> <select-paths (comma "
                 "separated)> <expected-select-ids>\n";
    return 2;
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
  expectEqual(mapData.readBinaryMap(), 0, "readBinaryMap");

  checkInputDataCorrectness(mapData, expectedData);

  DMFXInfo dInfo;
  InputAnalysisWindow window(&config, &dInfo, &mapData, nullptr);
  checkTreeStructureAndSelection(window, expectedTree, clickPath,
                                 expectedClickIDs, selectPaths,
                                 expectedSelectIDs);
  checkSizeHeaders(window);

  DMFXContext::deleteDefaultContext();

  if (Failures != 0)
    return 1;
  std::cout << "Input analysis tree probe passed\n";
  return 0;
}
