#include <QAction>
#include <QApplication>
#include <QByteArray>
#include <QLineEdit>
#include <QMetaObject>
#include <QPieSlice>
#include <QPushButton>
#include <QToolBar>

#include <dm/Charts/MapPieSeries.h>
#include <dm/Charts/SizeSummaryPieChartView.h>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/InputAnalysisWindow.h>
#include <dm/Layout/InputSectionWindow.h>
#include <dm/Layout/SearchGridLayout.h>
#include <dm/Layout/SearchWindow.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Widgets/InputSectionsTableView.h>
#include <dm/Widgets/MapTableView.h>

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

void expectEqual(size_t actual, size_t expected, const std::string &what) {
  if (actual == expected)
    return;
  std::cerr << "FAIL: " << what << " expected " << expected << " got " << actual
            << "\n";
  ++Failures;
}

QToolBar *findSummaryToolbar(QWidget &window) {
  for (QToolBar *toolBar : window.findChildren<QToolBar *>()) {
    if (toolBar && toolBar->windowTitle() == QStringLiteral("SummaryToolBar"))
      return toolBar;
  }
  return nullptr;
}

QAction *findAction(QToolBar &toolBar, const QString &objectName) {
  for (QAction *action : toolBar.actions()) {
    if (action && action->objectName() == objectName)
      return action;
  }
  return nullptr;
}

QPieSlice *findCodeSlice(DMFX::MapPieSeries *series) {
  if (!series)
    return nullptr;
  for (QPieSlice *slice : series->slices()) {
    if (slice &&
        slice->label().section(':', 0, 0).trimmed() == QStringLiteral("Code"))
      return slice;
  }
  return nullptr;
}

size_t visibleRows(const DMFX::MapTableView *table) {
  if (!table)
    return 0;
  size_t rows = 0;
  for (int row = 0; row < table->rowCount(); ++row) {
    if (!table->isRowHidden(row))
      ++rows;
  }
  return rows;
}
} // namespace

int main(int argc, char **argv) {
  if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
  QApplication app(argc, argv);

  if (argc != 3 || (std::string(argv[1]) != "--elf" &&
                    std::string(argv[1]) != "--archive")) {
    std::cerr << "usage: " << argv[0] << " <--elf|--archive> <path>\n";
    return 2;
  }

  const bool archiveInput = std::string(argv[1]) == "--archive";
  DMFX::MapConfig config;
  if (archiveInput)
    config.setArchiveFileName(argv[2]);
  else
    config.setELFFileName(argv[2]);

  DMFX::MapData mapData(&config);
  expectEqual(mapData.readBinaryMap(), 0, "read relocatable input");
  expectEqual(mapData.getOutputSectionVector().size(), 0,
              "output section vector is empty");
  expectTrue(!mapData.getInputSectionVector().empty(),
             "input sections are populated");
  expectTrue(!mapData.getInputAnalysisInputSectionVector().empty(),
             "input analysis sections are populated");
  expectEqual(mapData.getInputAnalysisOutputSectionVector().size(), 0,
              "input analysis output sections are empty");

  for (const auto &section : mapData.getInputSectionVector()) {
    expectTrue(section.output_section_id >=
                   mapData.getOutputSectionVector().size(),
               "input section has no output section owner");
  }

  DMFX::DMFXInfo dInfo;
  DMFX::SummaryWindow summaryWindow(&config, &dInfo, &mapData, {}, nullptr);
  expectTrue(summaryWindow.validateWindow(), "validate summary window");

  QToolBar *toolbar = findSummaryToolbar(summaryWindow);
  expectTrue(toolbar != nullptr, "find summary toolbar");
  if (toolbar) {
    expectTrue(findAction(*toolbar, QStringLiteral("OutputSectionsAction")) ==
                   nullptr,
               "summary has no Output Sections action");
  }

  auto *pieChart = summaryWindow.getSizeSummaryPieChartViewForTesting();
  expectTrue(pieChart != nullptr, "get summary pie chart");
  DMFX::MapPieSeries *series = pieChart ? pieChart->getSeries() : nullptr;
  QPieSlice *codeSlice = findCodeSlice(series);
  expectTrue(codeSlice != nullptr, "find Code slice from input sections");
  if (series && codeSlice) {
    const bool invoked = QMetaObject::invokeMethod(
        series, "clicked", Qt::DirectConnection, Q_ARG(QPieSlice *, codeSlice));
    expectTrue(invoked, "invoke Code slice click");
    app.processEvents();
  }

  expectTrue(summaryWindow.getOutputSectionWindowForTesting() == nullptr,
             "summary slice does not open Output Sections");
  auto *inputSectionWindow = summaryWindow.getInputSectionWindowForTesting();
  expectTrue(inputSectionWindow != nullptr,
             "summary slice opens Input Sections");
  if (inputSectionWindow) {
    auto *inputTable = inputSectionWindow->getInputSectionsTableView();
    expectTrue(inputTable != nullptr, "find filtered Input Sections table");
    expectTrue(visibleRows(inputTable) > 0,
               "Code slice shows relocatable input sections");
  }

  auto *searchWindow =
      summaryWindow.showSearchView(QStringLiteral(".text"), false);
  expectTrue(searchWindow != nullptr, "open Search view");
  if (searchWindow) {
    auto *searchGrid = searchWindow->getSearchGridLayoutForTesting();
    expectTrue(searchGrid != nullptr, "get Search grid");
    if (searchGrid) {
      auto *inputTable = searchGrid->getInputSectionsTableView();
      auto *outputTable = searchGrid->getOutputSectionsTableView();
      expectTrue(visibleRows(inputTable) > 0,
                 "search finds relocatable input sections");
      expectEqual(outputTable ? outputTable->rowCount() : 0, 0,
                  "search Output Sections table is empty");
    }
  }

  auto *inputAnalysisWindow = summaryWindow.showInputAnalysisView();
  expectTrue(inputAnalysisWindow != nullptr, "open Input Analysis view");
  if (inputAnalysisWindow) {
    expectTrue(inputAnalysisWindow->validateWindow(),
               "validate Input Analysis view");
    expectTrue(
        !inputAnalysisWindow->dumpInputTreeForTesting().trimmed().isEmpty(),
        "input analysis tree is populated");
  }

  DMFX::DMFXContext::deleteDefaultContext();
  if (Failures != 0)
    return 1;

  std::cout
      << "Relocatable input routes sections only through Input Sections\n";
  std::cout << "Relocatable input probe passed\n";
  return 0;
}
