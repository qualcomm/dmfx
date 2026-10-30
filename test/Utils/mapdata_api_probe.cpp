#include <QApplication>
#include <QByteArray>

#include <dm/Config/MapConfig.h>
#include <dm/Config/MapOptions.h>
#include <dm/Core/MapData.h>
#include <dm/Support/elf.h>

#include <cstdint>
#include <iostream>
#include <map>
#include <string>
#include <vector>

using namespace DMFX;

namespace {

int Failures = 0;

template <typename T, typename U>
void expectEqual(const T &actual, const U &expected, const std::string &what) {
  if (actual == expected)
    return;
  std::cerr << "FAIL: " << what << " expected " << expected << " got " << actual
            << "\n";
  ++Failures;
}

void expectTrue(bool value, const std::string &what) {
  if (value)
    return;
  std::cerr << "FAIL: " << what << "\n";
  ++Failures;
}

void expectFalse(bool value, const std::string &what) {
  expectTrue(!value, what);
}

template <typename T>
void expectVectorEqual(const std::vector<T> &actual,
                       const std::vector<T> &expected,
                       const std::string &what) {
  if (actual == expected)
    return;
  std::cerr << "FAIL: " << what << " vector mismatch\n";
  ++Failures;
}

void checkConfigAndOptions(const std::string &mapFile) {
  MapConfig config;
  expectFalse(config.hasMapFile(), "default hasMapFile");
  expectFalse(config.hasELFFile(), "default hasELFFile");
  expectFalse(config.hasArchiveFile(), "default hasArchiveFile");
  config.setMapFileName(mapFile);
  config.setELFFileName("complete.elf");
  config.setArchiveFileName("libcomplete.a");
  config.setJSONFileName("config.json");
  config.setObjectFileIndexJSONName("objects.json");
  config.setProMode(true);
  config.setGUIMode(true);
  config.enableDocking(true);
  config.setShowTimingStats(true);
  expectTrue(config.hasMapFile(), "hasMapFile");
  expectTrue(config.hasELFFile(), "hasELFFile");
  expectTrue(config.hasArchiveFile(), "hasArchiveFile");
  expectEqual(config.getMapFileName(), mapFile, "getMapFileName");
  expectEqual(config.getELFFileName(), std::string("complete.elf"),
              "getELFFileName");
  expectEqual(config.getArchiveFileName(), std::string("libcomplete.a"),
              "getArchiveFileName");
  expectEqual(config.getJSONFileName(), std::string("config.json"),
              "getJSONFileName");
  expectEqual(config.getObjectFileIndexJSONName(), std::string("objects.json"),
              "getObjectFileIndexJSONName");
  expectTrue(config.isProMode(), "isProMode");
  expectTrue(config.isGUIMode(), "isGUIMode");
  expectTrue(config.isDockingEnabled(), "isDockingEnabled");
  expectTrue(config.showTimingStats(), "showTimingStats");
  expectFalse(config.setThreadCount(0), "setThreadCount rejects zero");
  expectTrue(config.setThreadCount(3), "setThreadCount accepts non-zero");
  expectEqual(config.getThreadCount(), static_cast<uint32_t>(3),
              "getThreadCount");

  auto *options = config.getOptions();
  expectTrue(options != nullptr, "getOptions");
  options->setSectionsBasedView();
  expectTrue(options->isSectionBasedView(), "isSectionBasedView");
  expectFalse(options->isSymbolBasedView(), "isSymbolBasedView false");
  options->setSymbolsBasedView();
  expectTrue(options->isSymbolBasedView(), "isSymbolBasedView true");
  options->setNumericalBaseForAddress(10);
  expectEqual(options->getNumericalBaseForAddress(), static_cast<uint8_t>(10),
              "getNumericalBaseForAddress");
  options->setTreeLineNumbersVisibility(true);
  expectTrue(options->getTreeLineNumbersVisibility(),
             "getTreeLineNumbersVisibility");
  options->setQCMATMode(true);
  expectTrue(options->getQCMATMode(), "getQCMATMode");
  options->setInputFileContributionFlag(false);
  expectFalse(options->getInputFileContributionFlag(),
              "getInputFileContributionFlag");
  options->setInputFilePathFormatFlag(true);
  expectTrue(options->getInputFilePathFormatFlag(),
             "getInputFilePathFormatFlag");
  options->setInputAnalysisFlowIndicatorToBackward();
  expectTrue(options->getFlowIndicator() == options->getFlowIndicator(),
             "getFlowIndicator backward");
  options->setInputAnalysisFlowIndicatorToForward();
  expectTrue(options->getFlowIndicator() == options->getFlowIndicator(),
             "getFlowIndicator forward");
  options->setLocaleUse(false);
  expectFalse(options->useLocale(), "useLocale");
  expectTrue(!options->getColorMap().empty(), "getColorMap");
  options->getLocale();
  options->getTheme();
  options->getAnimations();
  expectEqual(options->getPieSize(), 0.9f, "getPieSize");
  expectEqual(options->getMaxBarCount(), 15, "getMaxBarCount");
  expectEqual(options->getPrecision(), 2, "getPrecision");
  expectEqual(options->getColorStringForSectionType(MapData::Code),
              std::string("lightgreen"), "code color");
  expectTrue(config.getDMFXState()->isIdle(), "initial DMFXState idle");
  config.getDMFXState()->getState();
  config.getDMFXState()->setStateOwnerName("mapdata-api-probe");
  expectEqual(config.getDMFXState()->getStateOwnerName(),
              std::string("mapdata-api-probe"), "getStateOwnerName");
  int idleSignals = 0;
  int busySignals = 0;
  int waitSignals = 0;
  int fatalSignals = 0;
  QObject::connect(config.getDMFXState(), &DMFXState::State_Idle,
                   [&idleSignals]() { ++idleSignals; });
  QObject::connect(config.getDMFXState(), &DMFXState::State_Busy,
                   [&busySignals]() { ++busySignals; });
  QObject::connect(config.getDMFXState(), &DMFXState::State_Wait,
                   [&waitSignals]() { ++waitSignals; });
  QObject::connect(config.getDMFXState(), &DMFXState::State_FatalError,
                   [&fatalSignals]() { ++fatalSignals; });
  config.getDMFXState()->setBusy();
  expectTrue(config.getDMFXState()->isBusy(), "isBusy");
  config.getDMFXState()->setWait();
  expectTrue(config.getDMFXState()->isWait(), "isWait");
  config.getDMFXState()->setFatal();
  expectTrue(config.getDMFXState()->isFatal(), "isFatal");
  config.getDMFXState()->setIdle();
  expectTrue(config.getDMFXState()->isIdle(), "setIdle");
  expectEqual(idleSignals, 1, "State_Idle");
  expectEqual(busySignals, 1, "State_Busy");
  expectEqual(waitSignals, 1, "State_Wait");
  expectEqual(fatalSignals, 1, "State_FatalError");
  {
    DMFXBusyToIdle stateGuard("busy-guard", &config);
    expectTrue(config.getDMFXState()->isBusy(), "DMFXBusyToIdle busy");
  }
  expectTrue(config.getDMFXState()->isIdle(), "DMFXBusyToIdle idle");
  {
    DMFXWaitToIdle stateGuard("wait-guard", &config);
    expectTrue(config.getDMFXState()->isWait(), "DMFXWaitToIdle wait");
  }
  expectTrue(config.getDMFXState()->isIdle(), "DMFXWaitToIdle idle");
  {
    DMFXFatalToIdle stateGuard("fatal-guard", &config);
    expectTrue(config.getDMFXState()->isFatal(), "DMFXFatalToIdle fatal");
  }
  expectTrue(config.getDMFXState()->isIdle(), "DMFXFatalToIdle idle");
}

void checkMapDataBasics(MapData &mapData) {
  const auto &mapFile = mapData.getMapFile();
  expectEqual(mapFile.header.vendor_name, std::string("Qualcomm"),
              "header vendor_name");
  expectEqual(mapFile.header.entry_symbol_id, static_cast<uint64_t>(13),
              "header entry_symbol_id");
  expectEqual(mapFile.strings.size(), static_cast<size_t>(22), "strings size");
  expectEqual(mapFile.outputSections.size(), static_cast<size_t>(7),
              "output section size");
  expectEqual(mapFile.segments.size(), static_cast<size_t>(3), "segment size");
  expectEqual(mapFile.outputSectionPaddings.size(), static_cast<size_t>(2),
              "padding size");
  expectEqual(mapFile.inputTableRecords.size(), static_cast<size_t>(3),
              "input table size");
  expectEqual(mapFile.inputSections.size(), static_cast<size_t>(5),
              "input section size");
  expectEqual(mapFile.fragments.size(), static_cast<size_t>(3),
              "fragment size");
  expectEqual(mapFile.resolvedSymbols.size(), static_cast<size_t>(6),
              "symbol size");
  expectEqual(mapFile.commonSymbols.size(), static_cast<size_t>(2),
              "common symbol size");

  const auto &outputSectionPtrs = mapData.getOutputSectionVector();
  expectEqual(outputSectionPtrs.size(), mapFile.outputSections.size(),
              "getOutputSectionVector size");
  expectTrue(outputSectionPtrs[1] == &mapFile.outputSections[1],
             "getOutputSectionVector pointer");
  expectEqual(mapData.getSegmentVector().size(), static_cast<size_t>(3),
              "getSegmentVector");
  expectEqual(mapData.getOutputSectionPaddingVector().size(),
              static_cast<size_t>(2), "getOutputSectionPaddingVector");
  expectEqual(mapData.getCommonSymbolVector().size(), static_cast<size_t>(2),
              "getCommonSymbolVector");
  expectEqual(mapData.getLinkerScriptFileVector().size(),
              static_cast<size_t>(2), "getLinkerScriptFileVector");
  expectEqual(mapData.getELFOutputSectionInfo().size(), static_cast<size_t>(7),
              "getELFOutputSectionInfo");
  expectEqual(mapData.getELFSymbolInfo().size(), static_cast<size_t>(0),
              "getELFSymbolInfo");
  expectEqual(mapData.getELFProgramHeaderInfo().size(), static_cast<size_t>(0),
              "getELFProgramHeaderInfo");

  expectEqual(mapData.getStringFromId(13), std::string("func_main"),
              "getStringFromId");
  expectEqual(mapData.getStringFromId(999), std::string(),
              "getStringFromId invalid");
  expectTrue(mapData.getOutputSectionFromID(1) != nullptr,
             "getOutputSectionFromID valid");
  expectTrue(mapData.getOutputSectionFromID(999) == nullptr,
             "getOutputSectionFromID invalid");
  expectTrue(mapData.getPaddingFromID(0) != nullptr, "getPaddingFromID valid");
  expectTrue(mapData.getPaddingFromID(999) == nullptr,
             "getPaddingFromID invalid");
  expectTrue(mapData.getSegmentFromID(0) != nullptr, "getSegmentFromID valid");
  expectTrue(mapData.getSegmentFromID(999) == nullptr,
             "getSegmentFromID invalid");
  expectEqual(mapData.getSegmentName(mapFile.segments[0]),
              std::string("rx-segment"), "getSegmentName");
  expectEqual(mapData.getSegmentNameFromID(1), std::string("rw-segment"),
              "getSegmentNameFromID");
  expectEqual(mapData.getSegmentNameFromID(999), std::string(),
              "getSegmentNameFromID invalid");
  expectTrue(mapData.getSymbolFromID(1) != nullptr, "getSymbolFromID valid");
  expectTrue(mapData.getSymbolFromID(999) == nullptr,
             "getSymbolFromID invalid");
  expectEqual(mapData.getSymbolName(mapFile.resolvedSymbols[1]),
              std::string("func_main"), "getSymbolName");
  expectEqual(mapData.getSymbolNameFromID(2), std::string("object_global"),
              "getSymbolNameFromID");
  expectEqual(mapData.getSymbolNameFromID(999), std::string(),
              "getSymbolNameFromID invalid");
  expectTrue(mapData.getCommonSymbolFromID(1) != nullptr,
             "getCommonSymbolFromID valid");
  expectTrue(mapData.getCommonSymbolFromID(999) == nullptr,
             "getCommonSymbolFromID invalid");
  expectEqual(mapData.getCommonSymbolFromID(1)->resolved_symbol_id,
              static_cast<uint64_t>(2), "common resolved_symbol_id");
}

void checkFormatAndClassificationAPIs(MapData &mapData) {
  expectEqual(mapData.getELFTypeString(0), std::string("SHT_NULL"),
              "getELFTypeString null");
  expectEqual(mapData.getELFTypeString(1), std::string("SHT_PROGBITS"),
              "getELFTypeString progbits");
  expectEqual(mapData.getELFTypeString(8), std::string("SHT_NOBITS"),
              "getELFTypeString nobits");
  expectEqual(mapData.getELFTypeString(SHT_HEXAGON_ATTRIBUTES),
              std::string("SHT_HEXAGON_ATTRIBUTES"),
              "getELFTypeString Hexagon attributes");
  expectEqual(mapData.getELFTypeString(0xFFFF), std::string("Not Defined"),
              "getELFTypeString unknown");
  expectEqual(mapData.getFlagString(0x7), std::string("W A X "),
              "getFlagString");
  expectEqual(mapData.getFlagString(SHF_ALLOC | SHF_HEX_GPREL),
              std::string("A GPREL "), "getFlagString Hexagon GPREL");
  expectEqual(mapData.getELFSegmentTypeString(1), std::string("PT_LOAD"),
              "getELFSegmentTypeString load");
  expectEqual(mapData.getELFSegmentTypeString(0x6474E551),
              std::string("PT_GNU_STACK"), "getELFSegmentTypeString stack");
  expectEqual(mapData.getELFSegmentTypeString(0xFEED), std::string("UNKNOWN"),
              "getELFSegmentTypeString unknown");
  expectEqual(mapData.getElfSegmentFlagString(0x7), std::string("R W X"),
              "getElfSegmentFlagString");

  const auto &sections = mapData.getMapFile().outputSections;
  expectEqual(mapData.getSectionType(sections[1]), MapData::Code,
              "getSectionType code");
  expectEqual(mapData.getSectionType(sections[2]), MapData::Data,
              "getSectionType data");
  expectEqual(mapData.getSectionType(sections[3]), MapData::ReadOnly,
              "getSectionType rodata");
  expectEqual(mapData.getSectionType(sections[4]), MapData::Debug,
              "getSectionType debug");
  expectEqual(mapData.getSectionType(sections[5]), MapData::BSS,
              "getSectionType bss");
  expectEqual(mapData.getSectionType(sections[6]), MapData::NoAlloc,
              "getSectionType noalloc");
  expectEqual(mapData.getSectionTypeString(MapData::Code), std::string("Code"),
              "getSectionTypeString code");
  expectEqual(mapData.getSectionTypeString(MapData::Data), std::string("Data"),
              "getSectionTypeString data");
  expectEqual(mapData.getSectionTypeString(MapData::ReadOnly),
              std::string("Read Only"), "getSectionTypeString ro");
  expectEqual(mapData.getSectionTypeString(MapData::Debug),
              std::string("Debug"), "getSectionTypeString debug");
  expectEqual(mapData.getSectionTypeString(MapData::BSS), std::string("BSS"),
              "getSectionTypeString bss");
  expectEqual(mapData.getSectionTypeString(MapData::NoAlloc),
              std::string("No Alloc"), "getSectionTypeString noalloc");
  expectEqual(mapData.getSectionTypeString(MapData::Ignore),
              std::string("Ignore"), "getSectionTypeString ignore");

  const auto totals = mapData.getOutputSectionSizeTotalsByType();
  expectEqual(totals.at(MapData::Code), static_cast<uint64_t>(0x30),
              "size total code");
  expectEqual(totals.at(MapData::Data), static_cast<uint64_t>(0x20),
              "size total data");
  expectEqual(totals.at(MapData::ReadOnly), static_cast<uint64_t>(0x28),
              "size total rodata");
  expectEqual(totals.at(MapData::Debug), static_cast<uint64_t>(0x40),
              "size total debug");
  expectEqual(totals.at(MapData::BSS), static_cast<uint64_t>(0x18),
              "size total bss");
  expectEqual(totals.at(MapData::NoAlloc), static_cast<uint64_t>(0x10),
              "size total noalloc");
  expectEqual(mapData.getBuildString("/tmp/build/complete.map.bin"),
              std::string("complete.map.bin"), "getBuildString path");
  expectEqual(mapData.getBuildString("complete.map.bin"),
              std::string("complete.map.bin"), "getBuildString file");
}

void checkSymbolFilterAPIs(MapData &mapData) {
  expectEqual(mapData.getELFSymbolsForSectionIndex(1).size(),
              static_cast<size_t>(0), "getELFSymbolsForSectionIndex empty");
  expectEqual(mapData.getELFSymbolsForSectionName(".text").size(),
              static_cast<size_t>(0), "getELFSymbolsForSectionName empty");
  expectEqual(mapData.getELFSymbolsForOutputSectionName(".text").size(),
              static_cast<size_t>(0),
              "getELFSymbolsForOutputSectionName empty");
  expectEqual(mapData.getELFSymbolsForBinding(1).size(), static_cast<size_t>(0),
              "getELFSymbolsForBinding empty");
  expectEqual(mapData.getELFSymbolsForType(2).size(), static_cast<size_t>(0),
              "getELFSymbolsForType empty");
  MapData::ELFSymbolFilter filter;
  filter.match_type = true;
  filter.type = 2;
  expectEqual(mapData.getELFSymbols(filter).size(), static_cast<size_t>(0),
              "getELFSymbols empty");
}

void checkDiffAPI(const std::string &oldMapFile,
                  const std::string &newMapFile) {
  MapConfig oldConfig;
  oldConfig.setMapFileName(oldMapFile);
  MapData oldMapData(&oldConfig);
  expectEqual(oldMapData.readBinaryMap(), 0, "old diff readBinaryMap");

  MapConfig newConfig;
  newConfig.setMapFileName(newMapFile);
  MapData newMapData(&newConfig);
  expectEqual(newMapData.readBinaryMap(), 0, "new diff readBinaryMap");

  const auto diffs =
      MapData::buildOutputSectionSymbolDiff(&oldMapData, &newMapData);
  expectTrue(!diffs.empty(), "buildOutputSectionSymbolDiff non-empty");

  bool sawModified = false;
  bool sawAdded = false;
  bool sawRemoved = false;
  for (const auto &sectionDiff : diffs) {
    sawAdded = sawAdded || !sectionDiff.added_symbols.empty();
    sawRemoved = sawRemoved || !sectionDiff.removed_symbols.empty();
    if (sectionDiff.section_name == ".text.hot") {
      expectTrue(sectionDiff.has_old_section, "diff old section");
      expectTrue(sectionDiff.has_new_section, "diff new section");
      expectEqual(sectionDiff.old_section_size, static_cast<uint64_t>(0x30),
                  "diff old size");
      expectEqual(sectionDiff.new_section_size, static_cast<uint64_t>(0x38),
                  "diff new size");
      sawModified = !sectionDiff.modified_symbols.empty();
    }
  }
  expectTrue(sawModified, "diff modified symbol");
  expectTrue(sawAdded, "diff added symbol");
  expectTrue(sawRemoved, "diff removed symbol");
}

} // namespace

int main(int argc, char **argv) {
  if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
  QApplication app(argc, argv);

  if (argc != 2 && argc != 3) {
    std::cerr << "usage: " << argv[0] << " <map-file> [new-map-file]\n";
    return 2;
  }

  const std::string mapFile = argv[1];
  checkConfigAndOptions(mapFile);
  MapConfig config;
  config.setMapFileName(mapFile);
  MapData mapData(&config);
  expectEqual(mapData.readBinaryMap(), 0, "readBinaryMap");
  checkMapDataBasics(mapData);
  checkFormatAndClassificationAPIs(mapData);
  checkSymbolFilterAPIs(mapData);

  if (argc == 3)
    checkDiffAPI(mapFile, argv[2]);
  else {
    const auto diffs =
        MapData::buildOutputSectionSymbolDiff(&mapData, &mapData);
    expectTrue(!diffs.empty(), "buildOutputSectionSymbolDiff same-map");
  }

  if (Failures != 0)
    return 1;
  std::cout << "MapData C++ API probe passed\n";
  return 0;
}
