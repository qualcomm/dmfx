#include <QAction>
#include <QApplication>
#include <QByteArray>
#include <QMetaObject>
#include <QPieSlice>
#include <QToolBar>

#include <dm/Charts/MapPieSeries.h>
#include <dm/Charts/SizeSummaryPieChartView.h>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Widgets/MapTableWidgetItem.h>
#include <dm/Widgets/OutputSectionTableView.h>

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

QPieSlice *findSlice(DMFX::MapPieSeries *series,
                     const QString &sectionTypeName) {
  if (!series)
    return nullptr;
  for (QPieSlice *slice : series->slices()) {
    if (!slice)
      continue;
    const QString label = slice->label().section(':', 0, 0).trimmed();
    if (label == sectionTypeName)
      return slice;
  }
  return nullptr;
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
  expectEqual(mapData.readBinaryMap(), 0, "readBinaryMap");

  DMFX::DMFXInfo dInfo;
  DMFX::SummaryWindow summaryWindow(&config, &dInfo, &mapData, {}, nullptr);
  expectTrue(summaryWindow.validateWindow(), "validate summary window");

  DMFX::SizeSummaryPieChartView *pieChartView =
      summaryWindow.getSizeSummaryPieChartViewForTesting();
  expectTrue(pieChartView != nullptr, "get summary pie chart view");
  if (!pieChartView) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  DMFX::MapPieSeries *series = pieChartView->getSeries();
  expectTrue(series != nullptr, "get summary pie series");
  QPieSlice *codeSlice = findSlice(series, QStringLiteral("Code"));
  expectTrue(codeSlice != nullptr, "find Code slice");
  if (!series || !codeSlice) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  const bool invokeOk = QMetaObject::invokeMethod(
      series, "clicked", Qt::DirectConnection, Q_ARG(QPieSlice *, codeSlice));
  expectTrue(invokeOk, "invoke summary slice click");
  app.processEvents();

  DMFX::OutputSectionWindow *outputSectionWindow =
      summaryWindow.getOutputSectionWindowForTesting();
  expectTrue(outputSectionWindow != nullptr,
             "slice click launches Output Sections window");
  if (!outputSectionWindow) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  auto *outputSectionTable =
      outputSectionWindow->findChild<DMFX::OutputSectionTableView *>(
          QStringLiteral("OutputSectionTableView"));
  expectTrue(outputSectionTable != nullptr, "find Output Section table view");
  if (!outputSectionTable) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  int visibleRows = 0;
  int hiddenRows = 0;
  for (int row = 0; row < outputSectionTable->rowCount(); ++row) {
    if (outputSectionTable->isRowHidden(row)) {
      ++hiddenRows;
      continue;
    }

    auto *rowItem = dynamic_cast<DMFX::MapTableWidgetItem *>(
        outputSectionTable->item(row, 0));
    expectTrue(rowItem != nullptr, "visible row has map table item");
    if (!rowItem)
      continue;
    const auto *outputSection =
        mapData.getOutputSectionFromID(rowItem->getTableDataID());
    expectTrue(outputSection != nullptr, "visible row resolves output section");
    if (!outputSection)
      continue;

    const auto sectionType = mapData.getSectionType(*outputSection);
    expectTrue(sectionType == DMFX::MapData::SectionType::Code,
               "visible row section type is Code");
    ++visibleRows;
  }

  expectTrue(visibleRows > 0, "Code slice shows at least one output section");
  expectTrue(hiddenRows > 0, "Code slice hides non-Code output sections");

  std::cout << "Summary slice click opened filtered Output Sections\n";
  std::cout << "Summary slice type filter: Code\n";

  QToolBar *summaryToolbar = findSummaryToolbar(summaryWindow);
  expectTrue(summaryToolbar != nullptr, "find summary toolbar");
  if (!summaryToolbar) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  QAction *outputSectionsAction =
      findAction(*summaryToolbar, QStringLiteral("OutputSectionsAction"));
  expectTrue(outputSectionsAction != nullptr, "find Output Sections action");
  if (!outputSectionsAction) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  outputSectionsAction->trigger();
  app.processEvents();

  int visibleRowsAfterToolbarLaunch = 0;
  int nonCodeVisibleRows = 0;
  for (int row = 0; row < outputSectionTable->rowCount(); ++row) {
    if (outputSectionTable->isRowHidden(row))
      continue;
    ++visibleRowsAfterToolbarLaunch;
    auto *rowItem = dynamic_cast<DMFX::MapTableWidgetItem *>(
        outputSectionTable->item(row, 0));
    if (!rowItem)
      continue;
    const auto *outputSection =
        mapData.getOutputSectionFromID(rowItem->getTableDataID());
    if (!outputSection)
      continue;
    if (mapData.getSectionType(*outputSection) != DMFX::MapData::Code)
      ++nonCodeVisibleRows;
  }

  int expectedAllOutputSectionRows = 0;
  for (const auto *outputSection : mapData.getOutputSectionVector()) {
    if (!outputSection || outputSection->output_section_size == 0)
      continue;
    ++expectedAllOutputSectionRows;
  }

  expectEqual(visibleRowsAfterToolbarLaunch, expectedAllOutputSectionRows,
              "toolbar launch shows all output sections");
  expectTrue(nonCodeVisibleRows > 0,
             "toolbar launch includes non-Code output sections");
  std::cout << "Toolbar Output Sections shows all rows\n";
  std::cout << "Toolbar Output Sections visible rows: "
            << visibleRowsAfterToolbarLaunch << "\n";

  DMFX::DMFXContext::deleteDefaultContext();
  if (Failures != 0)
    return 1;

  std::cout << "Summary slice probe passed\n";
  return 0;
}
