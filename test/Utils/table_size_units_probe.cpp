#include <QApplication>
#include <QByteArray>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QToolButton>

#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/DiffWindow.h>
#include <dm/Layout/ELFDiffWindow.h>
#include <dm/Support/Util.h>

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

  if (argc != 2) {
    std::cerr << "usage: " << argv[0] << " <map-file>\n";
    return 2;
  }

  DMFX::MapConfig oldConfig;
  oldConfig.setMapFileName(argv[1]);
  DMFX::MapConfig newConfig;
  newConfig.setMapFileName(argv[1]);

  DMFX::MapData oldMapData(&oldConfig);
  DMFX::MapData newMapData(&newConfig);
  expectTrue(oldMapData.readBinaryMap() == 0, "read old map");
  expectTrue(newMapData.readBinaryMap() == 0, "read new map");

  DMFX::DMFXInfo dInfo;
  DMFX::DiffWindow diffWindow(&oldConfig, &newConfig, &dInfo, &oldMapData,
                              &newMapData);
  expectTrue(diffWindow.validateWindow(), "validate Diff window");
  expectTrue(diffWindow.findChild<QToolButton *>(
                 QStringLiteral("ColumnsToolButton")) != nullptr,
             "find Diff Columns button");

  DMFX::ELFDiffWindow elfDiffWindow(&oldConfig, &newConfig, &dInfo, &oldMapData,
                                    &newMapData);
  expectTrue(elfDiffWindow.findChild<QToolButton *>(
                 QStringLiteral("ColumnsToolButton")) != nullptr,
             "find ELF Diff Columns button");

  expectTrue(DMFX::Util::getSizeUnit({0, 1024, 1536}) ==
                 DMFX::Util::SizeUnit::KB,
             "select KB from smallest non-zero value");
  expectTrue(DMFX::Util::getSizeUnit({1024 * 1024, 3 * 1024 * 1024}) ==
                 DMFX::Util::SizeUnit::MB,
             "select MB from smallest non-zero value");
  expectTrue(DMFX::Util::getSizeUnit({0, 0}) == DMFX::Util::SizeUnit::Bytes,
             "all-zero values use Bytes");
  expectTrue(DMFX::Util::formatSize(1536, DMFX::Util::SizeUnit::KB) ==
                 QStringLiteral("1.5"),
             "format fractional KB value");
  expectTrue(DMFX::Util::formatSizeDelta(
                 1024, 3072, DMFX::Util::SizeUnit::KB) == QStringLiteral("+2"),
             "format scaled size delta");
  expectTrue(DMFX::Util::formatExactBytes(1536) == QStringLiteral("1536 Bytes"),
             "format exact-byte tooltip");

  const QStringList unitlessSizeHeaders = {
      "Size",  "File Size", "Memory Size",  "Old Size",  "New Size",
      "Delta", "Padding",   "Padding Size", "Entry Size"};
  const QStringList sizeUnits = {"(Bytes)", "(KB)", "(MB)", "(GB)", "(TB)"};
  int unitHeaderCount = 0;
  int exactByteTooltipCount = 0;
  const auto tables = diffWindow.findChildren<QTableWidget *>();
  expectTrue(tables.size() >= 4, "find Diff tables");
  for (const auto *table : tables) {
    for (int column = 0; column < table->columnCount(); ++column) {
      const auto *header = table->horizontalHeaderItem(column);
      if (!header)
        continue;
      const QString text = header->text();
      expectTrue(!unitlessSizeHeaders.contains(text),
                 "Diff table has no unitless size header");
      bool hasSizeUnit = false;
      for (const QString &unit : sizeUnits)
        hasSizeUnit = hasSizeUnit || text.endsWith(unit);
      if (!hasSizeUnit)
        continue;
      ++unitHeaderCount;
      for (int row = 0; row < table->rowCount(); ++row) {
        const auto *item = table->item(row, column);
        if (item && item->toolTip().contains(QStringLiteral("Bytes")))
          ++exactByteTooltipCount;
      }
    }
  }
  expectTrue(unitHeaderCount == 13, "Diff unit-labeled header count");
  expectTrue(exactByteTooltipCount > 0, "Diff exact-byte tooltips");

  DMFX::DMFXContext::deleteDefaultContext();
  if (Failures != 0)
    return 1;
  std::cout << "Table size units probe passed\n";
  return 0;
}
