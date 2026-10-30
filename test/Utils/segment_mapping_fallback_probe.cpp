#include <QApplication>
#include <QByteArray>

#include <dm/Charts/DMFXStatusBar.h>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/SegmentsWindow.h>
#include <dm/Widgets/OutputSectionTableView.h>
#include <dm/Widgets/SegmentsTableView.h>

#include <iostream>
#include <string>

namespace {
int Failures = 0;

void expectTrue(bool condition, const std::string &what) {
  if (condition)
    return;
  std::cerr << "FAIL: " << what << "\n";
  ++Failures;
}
} // namespace

int main(int argc, char **argv) {
  if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
  QApplication app(argc, argv);

  if (argc < 2 || argc > 3) {
    std::cerr << "usage: " << argv[0] << " <map-file> [elf-file]\n";
    return 2;
  }

  DMFX::MapConfig config;
  config.setMapFileName(argv[1]);
  if (argc == 3)
    config.setELFFileName(argv[2]);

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

  expectTrue(segmentsTable->rowCount() >= 1, "Segments table has rows");
  if (segmentsTable->rowCount() < 1) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  segmentsTable->handleSegmentCellClick(0, 0);
  app.processEvents();

  auto *statusBar =
      qobject_cast<DMFX::DMFXStatusBar *>(segmentsWindow.statusBar());
  expectTrue(statusBar != nullptr, "find Segments status bar");

  auto *outputSectionWindow = segmentsWindow.getOutputSectionWindowForTesting();

  bool anyVisibleRow = false;
  if (outputSectionWindow) {
    auto *outputSectionTable =
        outputSectionWindow->findChild<DMFX::OutputSectionTableView *>(
            QStringLiteral("OutputSectionTableView"));
    if (outputSectionTable) {
      for (int row = 0; row < outputSectionTable->rowCount(); ++row) {
        if (!outputSectionTable->isRowHidden(row)) {
          anyVisibleRow = true;
          break;
        }
      }
    }
  }
  std::cout << "Output Sections window opened: "
            << (outputSectionWindow ? "yes" : "no") << "\n";

  const QString statusMessage =
      statusBar ? statusBar->statusMessage() : QString();
  std::cout << "Status message: "
            << (statusMessage.isEmpty() ? "<empty>"
                                        : statusMessage.toStdString())
            << "\n";
  std::cout << "Output sections visible after click: "
            << (anyVisibleRow ? "yes" : "no") << "\n";

  DMFX::DMFXContext::deleteDefaultContext();
  if (Failures != 0)
    return 1;

  std::cout << "Segment mapping fallback probe passed\n";
  return 0;
}
