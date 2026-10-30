#include <QApplication>
#include <QByteArray>

#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/SegmentsWindow.h>
#include <dm/Widgets/MapTableWidgetItem.h>
#include <dm/Widgets/OutputSectionTableView.h>
#include <dm/Widgets/SegmentsTableView.h>

#include <iostream>
#include <string>

namespace {
constexpr int segmentNameColumn = 0;
constexpr int outputSectionNameColumn = 0;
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

  expectTrue(segmentsTable->rowCount() == 3, "Segments table row count");

  int segmentZeroRow = -1;
  for (int row = 0; row < segmentsTable->rowCount(); ++row) {
    auto *nameItem = dynamic_cast<DMFX::MapTableWidgetItem *>(
        segmentsTable->item(row, segmentNameColumn));
    expectTrue(nameItem != nullptr, "find segment name item");
    if (!nameItem)
      continue;

    const std::string expectedName =
        "Segment " + std::to_string(nameItem->getTableDataID() + 1);
    expectEqual(nameItem->text().toStdString(), expectedName,
                "unnamed segment numbered label");

    if (nameItem->getTableDataID() == 0)
      segmentZeroRow = row;
  }
  std::cout
      << "Unnamed segments table numbered: Segment 1,Segment 2,Segment 3\n";

  expectTrue(segmentZeroRow >= 0, "find segment 0 row");
  if (segmentZeroRow < 0) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  segmentsTable->handleSegmentCellClick(segmentZeroRow, segmentNameColumn);
  app.processEvents();

  auto *outputSectionWindow = segmentsWindow.getOutputSectionWindowForTesting();
  expectTrue(outputSectionWindow != nullptr,
             "segment click opens Output Sections window");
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

  int textHotRow = -1;
  for (int row = 0; row < outputSectionTable->rowCount(); ++row) {
    if (outputSectionTable->isRowHidden(row))
      continue;
    if (readCellText(outputSectionTable, row, outputSectionNameColumn) ==
        ".text.hot") {
      textHotRow = row;
      break;
    }
  }
  expectTrue(textHotRow >= 0, "find visible .text.hot output section row");
  if (textHotRow >= 0) {
    const std::string segments = readCellText(outputSectionTable, textHotRow,
                                              outputSectionSegmentsColumn);
    expectEqual(segments, "Segment 1,Segment 2",
                "output section segments column numbered");
    std::cout << "Output section .text.hot segments: " << segments << "\n";
  }

  DMFX::DMFXContext::deleteDefaultContext();
  if (Failures != 0)
    return 1;

  std::cout << "Segments numbered probe passed\n";
  return 0;
}
