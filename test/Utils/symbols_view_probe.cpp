#include <QAction>
#include <QApplication>
#include <QByteArray>
#include <QTableWidgetItem>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Layout/SymbolsWindow.h>
#include <dm/Widgets/SymbolsTableView.h>

#include <iostream>
#include <limits>
#include <string>

namespace {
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

void expectEqual(int actual, int expected, const std::string &what) {
  if (actual == expected)
    return;
  std::cerr << "FAIL: " << what << " expected " << expected << " got " << actual
            << "\n";
  ++Failures;
}

std::string cellText(const QTableWidget *table, int row, int column) {
  const QTableWidgetItem *item = table->item(row, column);
  if (!item)
    return {};
  return item->text().toStdString();
}

bool isSizeHeader(const QString &text, const QString &label) {
  return QStringList{label + " (Bytes)", label + " (KB)", label + " (MB)",
                     label + " (GB)", label + " (TB)"}
      .contains(text);
}

uint64_t exactByteValue(const QTableWidgetItem *item) {
  if (!item)
    return std::numeric_limits<uint64_t>::max();
  QString text = item->toolTip();
  text.remove(QStringLiteral(" Bytes"));
  text.remove(QLatin1Char(','));
  bool ok = false;
  const uint64_t value = text.toULongLong(&ok);
  return ok ? value : std::numeric_limits<uint64_t>::max();
}

QAction *findSymbolsAction(QWidget &window) {
  for (QAction *action : window.findChildren<QAction *>()) {
    QString actionText = action->text();
    actionText.remove(QLatin1Char('&'));
    if (action->objectName() == QStringLiteral("SymbolsAction") ||
        actionText == QStringLiteral("Symbols"))
      return action;
  }
  return nullptr;
}
} // namespace

int main(int argc, char **argv) {
  if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
  QApplication app(argc, argv);

  if (argc != 10) {
    std::cerr << "usage: " << argv[0]
              << " <input-file> <expected-row-count> <expected-first-name> "
                 "<expected-first-size> <expected-first-value> "
                 "<expected-first-type> <expected-first-section> "
                 "<expected-first-input-file> <expected-first-archive>\n";
    return 2;
  }

  DMFX::MapConfig config;
  config.setMapFileName(argv[1]);
  DMFX::MapData mapData(&config);
  expectEqual(mapData.readBinaryMap(), 0, "readBinaryMap");

  DMFX::DMFXInfo dInfo;
  DMFX::SummaryWindow summaryWindow(&config, &dInfo, &mapData, {}, nullptr);
  QAction *symbolsAction = findSymbolsAction(summaryWindow);
  expectTrue(symbolsAction != nullptr, "find Symbols toolbar action");
  if (symbolsAction) {
    std::cout << "Summary Symbols toolbar action found\n";
    symbolsAction->trigger();
  }

  DMFX::SymbolsWindow *symbolsWindow =
      summaryWindow.getSymbolsWindowForTesting();
  expectTrue(symbolsWindow != nullptr, "symbols window launched");
  if (!symbolsWindow)
    return 1;

  expectTrue(symbolsWindow->validateWindow(), "validate symbols window");
  DMFX::SymbolsTableView *table = symbolsWindow->getSymbolsTableView();
  expectTrue(table != nullptr, "symbols table exists");
  if (!table)
    return 1;

  const int expectedRowCount = QString::fromLocal8Bit(argv[2]).toInt();
  expectEqual(table->rowCount(), expectedRowCount, "symbol row count");
  expectEqual(table->columnCount(), 9, "symbol column count");
  expectTrue(isSizeHeader(table->horizontalHeaderItem(1)->text(), "Size"),
             "symbol size header");
  expectEqual(cellText(table, 0, 0), argv[3], "largest symbol name");
  expectTrue(exactByteValue(table->item(0, 1)) ==
                 QString::fromLocal8Bit(argv[4]).toULongLong(),
             "largest symbol size");
  expectEqual(cellText(table, 0, 2), argv[5], "largest symbol value");
  expectEqual(cellText(table, 0, 3), argv[6], "largest symbol type");
  expectEqual(cellText(table, 0, 5), argv[7], "largest symbol section");
  expectEqual(cellText(table, 0, 7), argv[8], "largest symbol input file");
  expectEqual(cellText(table, 0, 8), argv[9], "largest symbol archive");

  for (int column = 0; column < table->columnCount(); ++column) {
    const auto *header = table->horizontalHeaderItem(column);
    const std::string headerText = header ? header->text().toStdString() : "";
    expectTrue(headerText != "Segment" && headerText != "Segment Name",
               "symbols table has no segment column");
  }

  uint64_t previousSize = std::numeric_limits<uint64_t>::max();
  for (int row = 0; row < table->rowCount(); ++row) {
    const uint64_t size = exactByteValue(table->item(row, 1));
    expectTrue(size != std::numeric_limits<uint64_t>::max(),
               "parse symbol size");
    expectTrue(size <= previousSize, "symbols sorted by descending size");
    previousSize = size;
  }

  std::cout << "Symbol row count: " << table->rowCount() << "\n";
  std::cout << "Symbol rows:\n";
  std::cout << symbolsWindow->dumpSymbolsForTesting().toStdString();

  DMFX::DMFXContext::deleteDefaultContext();
  if (Failures != 0)
    return 1;

  std::cout << "Symbols view probe passed\n";
  return 0;
}
