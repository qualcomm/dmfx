#include <QApplication>
#include <QByteArray>
#include <QWidget>

#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/InputAnalysisWindow.h>
#include <dm/Layout/InputSectionWindow.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/SegmentsWindow.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Layout/SymbolsWindow.h>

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

void expectEqual(int actual, int expected, const std::string &what) {
  if (actual == expected)
    return;
  std::cerr << "FAIL: " << what << " expected " << expected << " got " << actual
            << "\n";
  ++Failures;
}

void printOverlayStats(const char *name, QWidget &window) {
  QWidget *overlay = window.findChild<QWidget *>("DMFXLoadingOverlay");
  const int showCount = window.property("dmLoadingOverlayShownCount").toInt();
  const int hideCount = window.property("dmLoadingOverlayHiddenCount").toInt();
  const int visible =
      window.property("dmLoadingOverlayVisible").toBool() ? 1 : 0;

  std::cout << name << " overlay object="
            << (overlay ? overlay->objectName().toStdString() : "<missing>")
            << "\n";
  std::cout << name << " overlay show_count=" << showCount << "\n";
  std::cout << name << " overlay hide_count=" << hideCount << "\n";
  std::cout << name << " overlay visible=" << visible << "\n";
}

} // namespace

int main(int argc, char **argv) {
  if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));

  QApplication app(argc, argv);

  if (argc != 2) {
    std::cerr << "usage: loading-spinner-probe <map-file>\n";
    return 1;
  }

  DMFX::MapConfig config;
  config.setMapFileName(argv[1]);

  DMFX::MapData mapData(&config);
  expectEqual(mapData.readBinaryMap(), 0, "readBinaryMap");

  DMFX::DMFXInfo dInfo;
  DMFX::SummaryWindow summaryWindow(&config, &dInfo, &mapData, {}, nullptr);
  expectTrue(summaryWindow.validateWindow(), "validate summary window");

  summaryWindow.show();
  summaryWindow.showMaximized();
  app.processEvents();

  auto *outputSectionsWindow = summaryWindow.showOutputSectionsView();
  auto *inputSectionsWindow = summaryWindow.showInputSectionsView();
  auto *symbolsWindow = summaryWindow.showSymbolsView();
  auto *inputAnalysisWindow = summaryWindow.showInputAnalysisView();
  auto *segmentsWindow = summaryWindow.showSegmentsView();

  expectTrue(outputSectionsWindow != nullptr, "launch output sections view");
  expectTrue(inputSectionsWindow != nullptr, "launch input sections view");
  expectTrue(symbolsWindow != nullptr, "launch symbols view");
  expectTrue(inputAnalysisWindow != nullptr, "launch input analysis view");
  expectTrue(segmentsWindow != nullptr, "launch segments view");

  if (outputSectionsWindow)
    outputSectionsWindow->showSymbolsView();

  app.processEvents();

  const int summaryShowCount =
      summaryWindow.property("dmLoadingOverlayShownCount").toInt();
  const int summaryHideCount =
      summaryWindow.property("dmLoadingOverlayHiddenCount").toInt();
  expectTrue(
      summaryShowCount >= 5,
      "summary overlay show count includes summary toolbar view launches");
  expectEqual(summaryHideCount, summaryShowCount,
              "summary overlay hide count equals show count");
  expectTrue(!summaryWindow.property("dmLoadingOverlayVisible").toBool(),
             "summary overlay hidden after view launches");

  if (outputSectionsWindow) {
    const int outputShowCount =
        outputSectionsWindow->property("dmLoadingOverlayShownCount").toInt();
    const int outputHideCount =
        outputSectionsWindow->property("dmLoadingOverlayHiddenCount").toInt();
    expectTrue(outputShowCount >= 1,
               "output sections overlay shown while opening symbols view");
    expectEqual(outputHideCount, outputShowCount,
                "output sections overlay hide count equals show count");
    expectTrue(
        !outputSectionsWindow->property("dmLoadingOverlayVisible").toBool(),
        "output sections overlay hidden after child launch");
  }

  printOverlayStats("Summary", summaryWindow);
  if (outputSectionsWindow)
    printOverlayStats("OutputSections", *outputSectionsWindow);

  const std::string summaryTitle = summaryWindow.windowTitle().toStdString();
  expectTrue(summaryTitle.find("[Idle]") == std::string::npos,
             "summary title does not contain idle state suffix");
  std::cout << "Summary title: " << summaryTitle << "\n";

  if (outputSectionsWindow) {
    const std::string outputTitle =
        outputSectionsWindow->windowTitle().toStdString();
    expectTrue(outputTitle.find("[Idle]") == std::string::npos,
               "output sections title does not contain idle state suffix");
    std::cout << "OutputSections title: " << outputTitle << "\n";
  }

  DMFX::DMFXContext::deleteDefaultContext();

  if (Failures != 0)
    return 1;

  std::cout << "Loading spinner probe passed\n";
  return 0;
}
