#include <QApplication>
#include <QByteArray>

#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/SegmentsWindow.h>
#include <dm/Widgets/OutputSectionTableView.h>
#include <dm/Widgets/SegmentsTableView.h>

#include <algorithm>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {
constexpr int segmentNameColumn = 0;
constexpr int segmentTypeColumn = 1;
constexpr int outputSectionsColumn = 9;
constexpr int outputSectionSegmentsColumn = 10;

int Failures = 0;

void expectTrue(bool condition, const std::string &what) {
  if (condition)
    return;
  std::cerr << "FAIL: " << what << "\n";
  ++Failures;
}

void expectEqual(const std::string &actual, const std::string &expected,
                 const std::string &what) {
  if (actual == expected)
    return;
  std::cerr << "FAIL: " << what << " expected " << expected << " got " << actual
            << "\n";
  ++Failures;
}

std::string readCellText(const QTableWidget *table, int row, int column) {
  if (!table)
    return {};
  const auto *item = table->item(row, column);
  if (!item)
    return {};
  return item->text().toStdString();
}

int findRowBySegmentName(const QTableWidget *table, const std::string &name) {
  if (!table)
    return -1;
  for (int row = 0; row < table->rowCount(); ++row) {
    if (readCellText(table, row, segmentNameColumn) == name)
      return row;
  }
  return -1;
}

std::vector<std::string>
collectVisibleOutputSectionNames(const DMFX::OutputSectionTableView *table) {
  std::vector<std::string> names;
  if (!table)
    return names;
  for (int row = 0; row < table->rowCount(); ++row) {
    if (table->isRowHidden(row))
      continue;
    const std::string name = readCellText(table, row, 0);
    if (!name.empty())
      names.push_back(name);
  }
  std::sort(names.begin(), names.end());
  return names;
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
  expectTrue(mapData.readBinaryMap() == 0, "readBinaryMap");

  DMFX::DMFXInfo dInfo;
  DMFX::SegmentsWindow segmentsWindow(&config, &dInfo, &mapData, nullptr);
  expectTrue(segmentsWindow.validateWindow(), "validate Segments window");

  auto *segmentsTable = segmentsWindow.getSegmentsTableView();
  expectTrue(segmentsTable != nullptr, "find Segments table");
  if (!segmentsTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  const int rowA = findRowBySegmentName(segmentsTable, "A");
  const int rowB = findRowBySegmentName(segmentsTable, "B");
  expectTrue(rowA >= 0, "find segment A row");
  expectTrue(rowB >= 0, "find segment B row");
  if (rowA < 0 || rowB < 0) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  const std::string typeA =
      readCellText(segmentsTable, rowA, segmentTypeColumn);
  const std::string typeB =
      readCellText(segmentsTable, rowB, segmentTypeColumn);
  expectEqual(typeA, "LOAD", "segment A type");
  expectEqual(typeB, "DYNAMIC", "segment B type");

  const std::string outputSectionsA =
      readCellText(segmentsTable, rowA, outputSectionsColumn);
  const std::string outputSectionsB =
      readCellText(segmentsTable, rowB, outputSectionsColumn);
  expectTrue(outputSectionsA.find(".dynamic") != std::string::npos,
             "segment A contains .dynamic");
  expectTrue(outputSectionsB.find(".dynamic") != std::string::npos,
             "segment B contains .dynamic");

  std::cout << "Segments table contains: A,B\n";
  std::cout << "Segment A type: " << typeA << "\n";
  std::cout << "Segment B type: " << typeB << "\n";

  segmentsTable->handleSegmentCellClick(rowB, segmentNameColumn);
  app.processEvents();

  auto *outputSectionWindow = segmentsWindow.getOutputSectionWindowForTesting();
  expectTrue(outputSectionWindow != nullptr,
             "segment B click opens Output Sections window");
  if (!outputSectionWindow) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  auto *outputSectionTable =
      outputSectionWindow->findChild<DMFX::OutputSectionTableView *>(
          QStringLiteral("OutputSectionTableView"));
  expectTrue(outputSectionTable != nullptr, "find Output Sections table");
  if (!outputSectionTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  expectTrue(outputSectionTable->columnCount() == 11,
             "Output Sections column count includes Segments");
  const auto *segmentsHeader =
      outputSectionTable->horizontalHeaderItem(outputSectionSegmentsColumn);
  expectEqual(segmentsHeader ? segmentsHeader->text().toStdString() : "",
              "Segments", "Output Sections Segments header");

  int dynamicOutputSectionRow = -1;
  for (int row = 0; row < outputSectionTable->rowCount(); ++row) {
    if (readCellText(outputSectionTable, row, 0) == ".dynamic") {
      dynamicOutputSectionRow = row;
      break;
    }
  }
  expectTrue(dynamicOutputSectionRow >= 0, "find dynamic output section row");
  const std::string dynamicOutputSectionSegments =
      dynamicOutputSectionRow >= 0
          ? readCellText(outputSectionTable, dynamicOutputSectionRow,
                         outputSectionSegmentsColumn)
          : std::string();
  expectEqual(dynamicOutputSectionSegments, "A,B",
              "dynamic output section segments");

  const auto visibleOutputSections =
      collectVisibleOutputSectionNames(outputSectionTable);
  expectTrue(visibleOutputSections.size() == 1,
             "segment B filter produces one output section");
  expectEqual(visibleOutputSections.empty() ? std::string()
                                            : visibleOutputSections.front(),
              ".dynamic", "segment B filtered output section");

  if (!visibleOutputSections.empty())
    std::cout << "Segment B click filtered output sections: "
              << visibleOutputSections.front() << "\n";
  std::cout << "Dynamic output section segments: "
            << dynamicOutputSectionSegments << "\n";

  DMFX::DMFXContext::deleteDefaultContext();
  if (Failures != 0)
    return 1;

  std::cout << "Segment info probe passed\n";
  return 0;
}
