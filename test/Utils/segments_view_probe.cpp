#include <QAction>
#include <QApplication>
#include <QByteArray>
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QToolBar>
#include <QToolButton>

#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/SearchGridLayout.h>
#include <dm/Layout/SearchWindow.h>
#include <dm/Layout/SegmentsWindow.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Widgets/MapTableView.h>
#include <dm/Widgets/MapTableWidgetItem.h>
#include <dm/Widgets/OutputSectionTableView.h>
#include <dm/Widgets/SegmentsTableView.h>

#include <iostream>
#include <limits>
#include <string>
#include <unordered_set>

namespace {
int Failures = 0;
using DMFX::MapDataTypes;

void expectTrue(bool condition, const std::string &what) {
  if (condition)
    return;
  std::cerr << "FAIL: " << what << "\n";
  ++Failures;
}

QToolBar *findSummaryToolbar(QWidget &window) {
  for (QToolBar *toolBar : window.findChildren<QToolBar *>()) {
    if (toolBar && toolBar->windowTitle() == QStringLiteral("SummaryToolBar"))
      return toolBar;
  }
  return nullptr;
}

QToolBar *findSegmentsToolbar(QWidget &window) {
  for (QToolBar *toolBar : window.findChildren<QToolBar *>()) {
    if (toolBar && toolBar->windowTitle() == QStringLiteral("SegmentsToolBar"))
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

std::unordered_set<MapDataTypes::OutputSectionIDType>
collectAllRenderableOutputSections(const DMFX::MapData &mapData) {
  std::unordered_set<MapDataTypes::OutputSectionIDType> ids;
  const auto &outputSections = mapData.getOutputSectionVector();
  for (size_t index = 0; index < outputSections.size(); ++index) {
    const auto *outputSection = outputSections[index];
    if (!outputSection || outputSection->output_section_size == 0)
      continue;
    ids.insert(static_cast<MapDataTypes::OutputSectionIDType>(index));
  }
  return ids;
}

std::unordered_set<MapDataTypes::OutputSectionIDType>
collectRenderableOutputSectionsForSegment(
    const DMFX::MapData &mapData, MapDataTypes::SegmentIDType segmentID) {
  std::unordered_set<MapDataTypes::OutputSectionIDType> ids;
  const auto *segment = mapData.getSegmentFromID(segmentID);
  if (!segment)
    return ids;

  for (uint32_t outputSectionID : segment->output_section_id) {
    const auto typedID =
        static_cast<MapDataTypes::OutputSectionIDType>(outputSectionID);
    const auto *outputSection = mapData.getOutputSectionFromID(typedID);
    if (!outputSection || outputSection->output_section_size == 0)
      continue;
    ids.insert(typedID);
  }
  return ids;
}

bool chooseSegmentForFiltering(
    const DMFX::MapData &mapData, MapDataTypes::SegmentIDType *segmentID,
    std::unordered_set<MapDataTypes::OutputSectionIDType> *expectedIDs) {
  if (!segmentID || !expectedIDs)
    return false;

  const auto allRenderable = collectAllRenderableOutputSections(mapData);
  const auto &segments = mapData.getSegmentVector();
  if (segments.empty())
    return false;

  bool foundSegment = false;
  MapDataTypes::SegmentIDType selectedID = 0;
  size_t selectedCount = std::numeric_limits<size_t>::max();

  for (size_t index = 0; index < segments.size(); ++index) {
    const auto currentID = static_cast<MapDataTypes::SegmentIDType>(index);
    const auto currentIDs =
        collectRenderableOutputSectionsForSegment(mapData, currentID);
    if (currentIDs.empty())
      continue;

    const size_t currentCount = currentIDs.size();
    const bool strictSubset = currentCount < allRenderable.size();
    if (!foundSegment || (strictSubset && currentCount < selectedCount) ||
        (strictSubset && selectedCount == allRenderable.size() &&
         currentCount <= selectedCount)) {
      foundSegment = true;
      selectedID = currentID;
      selectedCount = currentCount;
      *expectedIDs = currentIDs;
      if (strictSubset && currentCount == 1)
        break;
    }
  }

  if (!foundSegment)
    return false;

  *segmentID = selectedID;
  return true;
}

int findSegmentRowByID(DMFX::SegmentsTableView &table,
                       MapDataTypes::SegmentIDType segmentID) {
  for (int row = 0; row < table.rowCount(); ++row) {
    auto *rowItem =
        dynamic_cast<DMFX::MapTableWidgetItem *>(table.item(row, 0));
    if (!rowItem)
      continue;
    if (rowItem->getTableDataID() == segmentID)
      return row;
  }
  return -1;
}

std::unordered_set<MapDataTypes::OutputSectionIDType>
collectVisibleOutputSectionIDs(DMFX::OutputSectionTableView &table) {
  std::unordered_set<MapDataTypes::OutputSectionIDType> ids;
  for (int row = 0; row < table.rowCount(); ++row) {
    if (table.isRowHidden(row))
      continue;
    auto *rowItem =
        dynamic_cast<DMFX::MapTableWidgetItem *>(table.item(row, 0));
    if (!rowItem)
      continue;
    ids.insert(rowItem->getTableDataID());
  }
  return ids;
}

void expectSetEqual(
    const std::unordered_set<MapDataTypes::OutputSectionIDType> &actual,
    const std::unordered_set<MapDataTypes::OutputSectionIDType> &expected,
    const std::string &what) {
  if (actual == expected)
    return;

  std::cerr << "FAIL: " << what << " expected {";
  bool first = true;
  for (auto id : expected) {
    if (!first)
      std::cerr << ",";
    std::cerr << id;
    first = false;
  }
  std::cerr << "} got {";
  first = true;
  for (auto id : actual) {
    if (!first)
      std::cerr << ",";
    std::cerr << id;
    first = false;
  }
  std::cerr << "}\n";
  ++Failures;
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
  DMFX::SummaryWindow summaryWindow(&config, &dInfo, &mapData, {}, nullptr);
  expectTrue(summaryWindow.validateWindow(), "validate summary window");

  QToolBar *summaryToolbar = findSummaryToolbar(summaryWindow);
  expectTrue(summaryToolbar != nullptr, "find summary toolbar");
  if (!summaryToolbar)
    return 1;

  QAction *segmentsAction =
      findAction(*summaryToolbar, QStringLiteral("SegmentsAction"));
  expectTrue(segmentsAction != nullptr, "find Segments action");
  if (!segmentsAction)
    return 1;

  std::cout << "Summary Segments toolbar action found\n";
  segmentsAction->trigger();
  app.processEvents();

  DMFX::SegmentsWindow *segmentsWindow =
      summaryWindow.getSegmentsWindowForTesting();
  expectTrue(segmentsWindow != nullptr, "launch Segments window");
  if (!segmentsWindow)
    return 1;
  expectTrue(segmentsWindow->validateWindow(), "validate Segments window");
  std::cout << "Segments action launched\n";

  QToolBar *segmentsToolbar = findSegmentsToolbar(*segmentsWindow);
  expectTrue(segmentsToolbar != nullptr, "find Segments toolbar");
  expectTrue(segmentsToolbar &&
                 segmentsToolbar->findChild<QToolButton *>(
                     QStringLiteral("ColumnsToolButton")) != nullptr,
             "find Segments Columns button");
  if (!segmentsToolbar)
    return 1;

  auto *segmentsSearchInput = segmentsToolbar->findChild<QLineEdit *>(
      QStringLiteral("SegmentsSearchInput"));
  auto *segmentsRegexCheckBox = segmentsToolbar->findChild<QCheckBox *>(
      QStringLiteral("SegmentsRegexCheckbox"));
  auto *segmentsSearchButton = segmentsToolbar->findChild<QPushButton *>(
      QStringLiteral("SegmentsSearchButton"));
  expectTrue(segmentsSearchInput != nullptr, "find Segments search input");
  expectTrue(segmentsRegexCheckBox != nullptr,
             "find Segments wildcard checkbox");
  expectTrue(segmentsRegexCheckBox &&
                 segmentsRegexCheckBox->text() == QStringLiteral("Wildcard"),
             "Segments wildcard checkbox label");
  expectTrue(segmentsSearchButton != nullptr, "find Segments search button");
  if (!segmentsSearchInput || !segmentsRegexCheckBox || !segmentsSearchButton)
    return 1;
  std::cout << "Segments toolbar search controls found\n";

  segmentsSearchInput->setText(QStringLiteral("MAIN"));
  segmentsRegexCheckBox->setChecked(false);
  segmentsSearchButton->click();
  app.processEvents();

  DMFX::SearchWindow *searchWindow =
      segmentsWindow->getSearchWindowForTesting();
  expectTrue(searchWindow != nullptr, "Segments search opens SearchWindow");
  if (!searchWindow)
    return 1;
  std::cout << "Segments toolbar search launched\n";

  segmentsSearchInput->setText(QStringLiteral("*"));
  segmentsRegexCheckBox->setChecked(true);
  segmentsSearchButton->click();
  app.processEvents();
  DMFX::SearchGridLayout *searchGrid =
      searchWindow->getSearchGridLayoutForTesting();
  DMFX::MapTableView *searchSegmentsTable =
      searchGrid ? searchGrid->getSegmentsTableView() : nullptr;
  bool wildcardRowVisible = false;
  if (searchSegmentsTable) {
    for (int row = 0; row < searchSegmentsTable->rowCount(); ++row) {
      if (!searchSegmentsTable->isRowHidden(row)) {
        wildcardRowVisible = true;
        break;
      }
    }
  }
  expectTrue(wildcardRowVisible,
             "Segments wildcard search keeps matching rows visible");
  if (wildcardRowVisible)
    std::cout << "Segments toolbar wildcard search verified\n";

  DMFX::SegmentsTableView *segmentsTable =
      segmentsWindow->getSegmentsTableView();
  expectTrue(segmentsTable != nullptr, "find Segments table");
  if (!segmentsTable)
    return 1;
  const QString fileSizeHeader = segmentsTable->horizontalHeaderItem(6)->text();
  const QString memorySizeHeader =
      segmentsTable->horizontalHeaderItem(7)->text();
  expectTrue(fileSizeHeader.startsWith(QStringLiteral("File Size (")) &&
                 fileSizeHeader.endsWith(QLatin1Char(')')),
             "segment file size header");
  expectTrue(memorySizeHeader.startsWith(QStringLiteral("Memory Size (")) &&
                 memorySizeHeader.endsWith(QLatin1Char(')')),
             "segment memory size header");
  expectTrue(
      fileSizeHeader.mid(fileSizeHeader.indexOf(QLatin1Char('('))) ==
          memorySizeHeader.mid(memorySizeHeader.indexOf(QLatin1Char('('))),
      "segment size columns share a unit");
  if (segmentsTable->rowCount() > 0) {
    expectTrue(segmentsTable->item(0, 6)->toolTip().endsWith(" Bytes"),
               "segment file size exact-byte tooltip");
    expectTrue(segmentsTable->item(0, 7)->toolTip().endsWith(" Bytes"),
               "segment memory size exact-byte tooltip");
  }

  MapDataTypes::SegmentIDType selectedSegmentID = 0;
  std::unordered_set<MapDataTypes::OutputSectionIDType> expectedOutputIDs;
  expectTrue(chooseSegmentForFiltering(mapData, &selectedSegmentID,
                                       &expectedOutputIDs),
             "choose segment with mapped output sections");
  if (expectedOutputIDs.empty())
    return 1;

  const int segmentRow = findSegmentRowByID(*segmentsTable, selectedSegmentID);
  expectTrue(segmentRow >= 0, "find selected segment row");
  if (segmentRow < 0)
    return 1;

  segmentsTable->handleSegmentCellClick(segmentRow, 0);
  app.processEvents();

  DMFX::OutputSectionWindow *outputSectionWindow =
      segmentsWindow->getOutputSectionWindowForTesting();
  expectTrue(outputSectionWindow != nullptr,
             "segment click launches Output Sections window");
  if (!outputSectionWindow)
    return 1;

  auto *outputSectionTable =
      outputSectionWindow->findChild<DMFX::OutputSectionTableView *>(
          QStringLiteral("OutputSectionTableView"));
  expectTrue(outputSectionTable != nullptr, "find Output Sections table");
  if (!outputSectionTable)
    return 1;

  const auto actualVisibleIDs =
      collectVisibleOutputSectionIDs(*outputSectionTable);
  expectSetEqual(actualVisibleIDs, expectedOutputIDs,
                 "segment filter output section IDs");

  std::cout << "Segment click opened filtered Output Sections\n";
  std::cout << "Filtered segment id: " << selectedSegmentID << "\n";
  std::cout << "Filtered output section count: " << actualVisibleIDs.size()
            << "\n";

  DMFX::DMFXContext::deleteDefaultContext();
  if (Failures != 0)
    return 1;

  std::cout << "Segments view probe passed\n";
  return 0;
}
