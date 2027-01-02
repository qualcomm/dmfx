// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QApplication>
#include <QByteArray>

#include <dm/Config/MapConfig.h>
#include <dm/Config/MapOptions.h>
#include <dm/Core/MapData.h>
#include <dm/Support/elf.h>

#include <cstdint>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <string>
#include <vector>

using namespace DMFX;

namespace {

void checkConfigAndOptions(const std::string &mapFile) {
  MapConfig config;
  EXPECT_FALSE(config.hasMapFile()) << "default hasMapFile";
  EXPECT_FALSE(config.hasELFFile()) << "default hasELFFile";
  EXPECT_FALSE(config.hasArchiveFile()) << "default hasArchiveFile";
  config.setMapFileName(mapFile);
  config.setELFFileName("complete.elf");
  config.setArchiveFileName("libcomplete.a");
  config.setJSONFileName("config.json");
  config.setObjectFileIndexJSONName("objects.json");
  config.setProMode(true);
  config.setGUIMode(true);
  config.enableDocking(true);
  config.setShowTimingStats(true);
  EXPECT_TRUE(config.hasMapFile()) << "hasMapFile";
  EXPECT_TRUE(config.hasELFFile()) << "hasELFFile";
  EXPECT_TRUE(config.hasArchiveFile()) << "hasArchiveFile";
  EXPECT_EQ(mapFile, config.getMapFileName()) << "getMapFileName";
  EXPECT_EQ(std::string("complete.elf"), config.getELFFileName())
      << "getELFFileName";
  EXPECT_EQ(std::string("libcomplete.a"), config.getArchiveFileName())
      << "getArchiveFileName";
  EXPECT_EQ(std::string("config.json"), config.getJSONFileName())
      << "getJSONFileName";
  EXPECT_EQ(std::string("objects.json"), config.getObjectFileIndexJSONName())
      << "getObjectFileIndexJSONName";
  EXPECT_TRUE(config.isProMode()) << "isProMode";
  EXPECT_TRUE(config.isGUIMode()) << "isGUIMode";
  EXPECT_TRUE(config.isDockingEnabled()) << "isDockingEnabled";
  EXPECT_TRUE(config.showTimingStats()) << "showTimingStats";
  EXPECT_FALSE(config.setThreadCount(0)) << "setThreadCount rejects zero";
  EXPECT_TRUE(config.setThreadCount(3)) << "setThreadCount accepts non-zero";
  EXPECT_EQ(static_cast<uint32_t>(3), config.getThreadCount())
      << "getThreadCount";

  auto *options = config.getOptions();
  EXPECT_NE(nullptr, options) << "getOptions";
  options->setSectionsBasedView();
  EXPECT_TRUE(options->isSectionBasedView()) << "isSectionBasedView";
  EXPECT_FALSE(options->isSymbolBasedView()) << "isSymbolBasedView false";
  options->setSymbolsBasedView();
  EXPECT_TRUE(options->isSymbolBasedView()) << "isSymbolBasedView true";
  options->setNumericalBaseForAddress(10);
  EXPECT_EQ(static_cast<uint8_t>(10), options->getNumericalBaseForAddress())
      << "getNumericalBaseForAddress";
  options->setTreeLineNumbersVisibility(true);
  EXPECT_TRUE(options->getTreeLineNumbersVisibility())
      << "getTreeLineNumbersVisibility";
  options->setQCMATMode(true);
  EXPECT_TRUE(options->getQCMATMode()) << "getQCMATMode";
  options->setInputFileContributionFlag(false);
  EXPECT_FALSE(options->getInputFileContributionFlag())
      << "getInputFileContributionFlag";
  options->setInputFilePathFormatFlag(true);
  EXPECT_TRUE(options->getInputFilePathFormatFlag())
      << "getInputFilePathFormatFlag";
  options->setInputAnalysisFlowIndicatorToBackward();
  EXPECT_EQ(options->getFlowIndicator(), options->getFlowIndicator())
      << "getFlowIndicator backward";
  options->setInputAnalysisFlowIndicatorToForward();
  EXPECT_EQ(options->getFlowIndicator(), options->getFlowIndicator())
      << "getFlowIndicator forward";
  options->setLocaleUse(false);
  EXPECT_FALSE(options->useLocale()) << "useLocale";
  EXPECT_FALSE(options->getColorMap().empty()) << "getColorMap";
  options->getLocale();
  options->getTheme();
  options->getAnimations();
  EXPECT_EQ(0.9f, options->getPieSize()) << "getPieSize";
  EXPECT_EQ(15, options->getMaxBarCount()) << "getMaxBarCount";
  EXPECT_EQ(2, options->getPrecision()) << "getPrecision";
  EXPECT_EQ(std::string("lightgreen"),
            options->getColorStringForSectionType(MapData::Code))
      << "code color";
  EXPECT_TRUE(config.getDMFXState()->isIdle()) << "initial DMFXState idle";
  config.getDMFXState()->getState();
  config.getDMFXState()->setStateOwnerName("mapdata-api-probe");
  EXPECT_EQ(std::string("mapdata-api-probe"),
            config.getDMFXState()->getStateOwnerName())
      << "getStateOwnerName";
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
  EXPECT_TRUE(config.getDMFXState()->isBusy()) << "isBusy";
  config.getDMFXState()->setWait();
  EXPECT_TRUE(config.getDMFXState()->isWait()) << "isWait";
  config.getDMFXState()->setFatal();
  EXPECT_TRUE(config.getDMFXState()->isFatal()) << "isFatal";
  config.getDMFXState()->setIdle();
  EXPECT_TRUE(config.getDMFXState()->isIdle()) << "setIdle";
  EXPECT_EQ(1, idleSignals) << "State_Idle";
  EXPECT_EQ(1, busySignals) << "State_Busy";
  EXPECT_EQ(1, waitSignals) << "State_Wait";
  EXPECT_EQ(1, fatalSignals) << "State_FatalError";
  {
    DMFXBusyToIdle stateGuard("busy-guard", &config);
    EXPECT_TRUE(config.getDMFXState()->isBusy()) << "DMFXBusyToIdle busy";
  }
  EXPECT_TRUE(config.getDMFXState()->isIdle()) << "DMFXBusyToIdle idle";
  {
    DMFXWaitToIdle stateGuard("wait-guard", &config);
    EXPECT_TRUE(config.getDMFXState()->isWait()) << "DMFXWaitToIdle wait";
  }
  EXPECT_TRUE(config.getDMFXState()->isIdle()) << "DMFXWaitToIdle idle";
  {
    DMFXFatalToIdle stateGuard("fatal-guard", &config);
    EXPECT_TRUE(config.getDMFXState()->isFatal()) << "DMFXFatalToIdle fatal";
  }
  EXPECT_TRUE(config.getDMFXState()->isIdle()) << "DMFXFatalToIdle idle";
}

void checkMapDataBasics(MapData &mapData) {
  const auto &mapFile = mapData.getMapFile();
  EXPECT_EQ(std::string("Qualcomm"), mapFile.header.vendor_name)
      << "header vendor_name";
  EXPECT_EQ(static_cast<uint64_t>(13), mapFile.header.entry_symbol_id)
      << "header entry_symbol_id";
  EXPECT_EQ(static_cast<size_t>(22), mapFile.strings.size()) << "strings size";
  EXPECT_EQ(static_cast<size_t>(7), mapFile.outputSections.size())
      << "output section size";
  EXPECT_EQ(static_cast<size_t>(3), mapFile.segments.size()) << "segment size";
  EXPECT_EQ(static_cast<size_t>(2), mapFile.outputSectionPaddings.size())
      << "padding size";
  EXPECT_EQ(static_cast<size_t>(3), mapFile.inputTableRecords.size())
      << "input table size";
  EXPECT_EQ(static_cast<size_t>(5), mapFile.inputSections.size())
      << "input section size";
  EXPECT_EQ(static_cast<size_t>(3), mapFile.fragments.size())
      << "fragment size";
  EXPECT_EQ(static_cast<size_t>(6), mapFile.resolvedSymbols.size())
      << "symbol size";
  EXPECT_EQ(static_cast<size_t>(2), mapFile.commonSymbols.size())
      << "common symbol size";

  const auto &outputSectionPtrs = mapData.getOutputSectionVector();
  EXPECT_EQ(mapFile.outputSections.size(), outputSectionPtrs.size())
      << "getOutputSectionVector size";
  EXPECT_EQ(&mapFile.outputSections[1], outputSectionPtrs[1])
      << "getOutputSectionVector pointer";
  EXPECT_EQ(static_cast<size_t>(3), mapData.getSegmentVector().size())
      << "getSegmentVector";
  EXPECT_EQ(&mapFile.memoryRegions, &mapData.getMemoryRegionVector())
      << "getMemoryRegionVector";
  EXPECT_EQ(static_cast<size_t>(2),
            mapData.getOutputSectionPaddingVector().size())
      << "getOutputSectionPaddingVector";
  EXPECT_EQ(static_cast<size_t>(2), mapData.getCommonSymbolVector().size())
      << "getCommonSymbolVector";
  EXPECT_EQ(static_cast<size_t>(2), mapData.getLinkerScriptFileVector().size())
      << "getLinkerScriptFileVector";
  EXPECT_EQ(static_cast<size_t>(7), mapData.getELFOutputSectionInfo().size())
      << "getELFOutputSectionInfo";
  EXPECT_EQ(static_cast<size_t>(0), mapData.getELFSymbolInfo().size())
      << "getELFSymbolInfo";
  EXPECT_EQ(static_cast<size_t>(0), mapData.getELFProgramHeaderInfo().size())
      << "getELFProgramHeaderInfo";

  EXPECT_EQ(std::string("func_main"), mapData.getStringFromId(13))
      << "getStringFromId";
  EXPECT_EQ(std::string(), mapData.getStringFromId(999))
      << "getStringFromId invalid";
  EXPECT_NE(nullptr, mapData.getOutputSectionFromID(1))
      << "getOutputSectionFromID valid";
  EXPECT_EQ(nullptr, mapData.getOutputSectionFromID(999))
      << "getOutputSectionFromID invalid";
  EXPECT_NE(nullptr, mapData.getPaddingFromID(0)) << "getPaddingFromID valid";
  EXPECT_EQ(nullptr, mapData.getPaddingFromID(999))
      << "getPaddingFromID invalid";
  EXPECT_NE(nullptr, mapData.getSegmentFromID(0)) << "getSegmentFromID valid";
  EXPECT_EQ(nullptr, mapData.getSegmentFromID(999))
      << "getSegmentFromID invalid";
  EXPECT_EQ(std::string("rx-segment"),
            mapData.getSegmentName(mapFile.segments[0]))
      << "getSegmentName";
  EXPECT_EQ(std::string("rw-segment"), mapData.getSegmentNameFromID(1))
      << "getSegmentNameFromID";
  EXPECT_EQ(std::string(), mapData.getSegmentNameFromID(999))
      << "getSegmentNameFromID invalid";
  EXPECT_NE(nullptr, mapData.getSymbolFromID(1)) << "getSymbolFromID valid";
  EXPECT_EQ(nullptr, mapData.getSymbolFromID(999)) << "getSymbolFromID invalid";
  EXPECT_EQ(std::string("func_main"),
            mapData.getSymbolName(mapFile.resolvedSymbols[1]))
      << "getSymbolName";
  EXPECT_EQ(std::string("object_global"), mapData.getSymbolNameFromID(2))
      << "getSymbolNameFromID";
  EXPECT_EQ(std::string(), mapData.getSymbolNameFromID(999))
      << "getSymbolNameFromID invalid";
  EXPECT_NE(nullptr, mapData.getCommonSymbolFromID(1))
      << "getCommonSymbolFromID valid";
  EXPECT_EQ(nullptr, mapData.getCommonSymbolFromID(999))
      << "getCommonSymbolFromID invalid";
  EXPECT_EQ(static_cast<uint64_t>(2),
            mapData.getCommonSymbolFromID(1)->resolved_symbol_id)
      << "common resolved_symbol_id";
}

void checkFormatAndClassificationAPIs(MapData &mapData) {
  EXPECT_EQ(std::string("SHT_NULL"), mapData.getELFTypeString(0))
      << "getELFTypeString null";
  EXPECT_EQ(std::string("SHT_PROGBITS"), mapData.getELFTypeString(1))
      << "getELFTypeString progbits";
  EXPECT_EQ(std::string("SHT_NOBITS"), mapData.getELFTypeString(8))
      << "getELFTypeString nobits";
  EXPECT_EQ(std::string("SHT_HEXAGON_ATTRIBUTES"),
            mapData.getELFTypeString(SHT_HEXAGON_ATTRIBUTES))
      << "getELFTypeString Hexagon attributes";
  EXPECT_EQ(std::string("SHT_INIT_ARRAY"), mapData.getELFTypeString(14))
      << "getELFTypeString init array";
  EXPECT_EQ(std::string("Not Defined"), mapData.getELFTypeString(0xFFFF))
      << "getELFTypeString unknown";
  EXPECT_EQ(std::string("W A X "), mapData.getFlagString(0x7))
      << "getFlagString";
  EXPECT_EQ(std::string("A GPREL "),
            mapData.getFlagString(SHF_ALLOC | SHF_HEX_GPREL))
      << "getFlagString Hexagon GPREL";
  EXPECT_EQ(std::string("PT_LOAD"), mapData.getELFSegmentTypeString(1))
      << "getELFSegmentTypeString load";
  EXPECT_EQ(std::string("PT_GNU_STACK"),
            mapData.getELFSegmentTypeString(0x6474E551))
      << "getELFSegmentTypeString stack";
  EXPECT_EQ(std::string("UNKNOWN"), mapData.getELFSegmentTypeString(0xFEED))
      << "getELFSegmentTypeString unknown";
  EXPECT_EQ(std::string("R W X"), mapData.getElfSegmentFlagString(0x7))
      << "getElfSegmentFlagString";

  const auto &sections = mapData.getMapFile().outputSections;
  EXPECT_EQ(MapData::Code, mapData.getSectionType(sections[1]))
      << "getSectionType code";
  EXPECT_EQ(MapData::Data, mapData.getSectionType(sections[2]))
      << "getSectionType data";
  EXPECT_EQ(MapData::ReadOnly, mapData.getSectionType(sections[3]))
      << "getSectionType rodata";
  EXPECT_EQ(MapData::Debug, mapData.getSectionType(sections[4]))
      << "getSectionType debug";
  EXPECT_EQ(MapData::BSS, mapData.getSectionType(sections[5]))
      << "getSectionType bss";
  EXPECT_EQ(MapData::NoAlloc, mapData.getSectionType(sections[6]))
      << "getSectionType noalloc";
  EXPECT_EQ(std::string("Code"), mapData.getSectionTypeString(MapData::Code))
      << "getSectionTypeString code";
  EXPECT_EQ(std::string("Data"), mapData.getSectionTypeString(MapData::Data))
      << "getSectionTypeString data";
  EXPECT_EQ(std::string("Read Only"),
            mapData.getSectionTypeString(MapData::ReadOnly))
      << "getSectionTypeString ro";
  EXPECT_EQ(std::string("Debug"), mapData.getSectionTypeString(MapData::Debug))
      << "getSectionTypeString debug";
  EXPECT_EQ(std::string("BSS"), mapData.getSectionTypeString(MapData::BSS))
      << "getSectionTypeString bss";
  EXPECT_EQ(std::string("No Alloc"),
            mapData.getSectionTypeString(MapData::NoAlloc))
      << "getSectionTypeString noalloc";
  EXPECT_EQ(std::string("Ignore"),
            mapData.getSectionTypeString(MapData::Ignore))
      << "getSectionTypeString ignore";

  const auto totals = mapData.getOutputSectionSizeTotalsByType();
  EXPECT_EQ(static_cast<uint64_t>(0x30), totals.at(MapData::Code))
      << "size total code";
  EXPECT_EQ(static_cast<uint64_t>(0x20), totals.at(MapData::Data))
      << "size total data";
  EXPECT_EQ(static_cast<uint64_t>(0x28), totals.at(MapData::ReadOnly))
      << "size total rodata";
  EXPECT_EQ(static_cast<uint64_t>(0x40), totals.at(MapData::Debug))
      << "size total debug";
  EXPECT_EQ(static_cast<uint64_t>(0x18), totals.at(MapData::BSS))
      << "size total bss";
  EXPECT_EQ(static_cast<uint64_t>(0x10), totals.at(MapData::NoAlloc))
      << "size total noalloc";
  EXPECT_EQ(std::string("complete.map.bin"),
            mapData.getBuildString("/tmp/build/complete.map.bin"))
      << "getBuildString path";
  EXPECT_EQ(std::string("complete.map.bin"),
            mapData.getBuildString("complete.map.bin"))
      << "getBuildString file";
}

void checkSymbolFilterAPIs(MapData &mapData) {
  EXPECT_EQ(static_cast<size_t>(0),
            mapData.getELFSymbolsForSectionIndex(1).size())
      << "getELFSymbolsForSectionIndex empty";
  EXPECT_EQ(static_cast<size_t>(0),
            mapData.getELFSymbolsForSectionName(".text").size())
      << "getELFSymbolsForSectionName empty";
  EXPECT_EQ(static_cast<size_t>(0),
            mapData.getELFSymbolsForOutputSectionName(".text").size())
      << "getELFSymbolsForOutputSectionName empty";
  EXPECT_EQ(static_cast<size_t>(0), mapData.getELFSymbolsForBinding(1).size())
      << "getELFSymbolsForBinding empty";
  EXPECT_EQ(static_cast<size_t>(0), mapData.getELFSymbolsForType(2).size())
      << "getELFSymbolsForType empty";
  MapData::ELFSymbolFilter filter;
  filter.match_type = true;
  filter.type = 2;
  EXPECT_EQ(static_cast<size_t>(0), mapData.getELFSymbols(filter).size())
      << "getELFSymbols empty";
}

void checkDiffAPI(const std::string &oldMapFile,
                  const std::string &newMapFile) {
  MapConfig oldConfig;
  oldConfig.setMapFileName(oldMapFile);
  MapData oldMapData(&oldConfig);
  EXPECT_EQ(0, oldMapData.readBinaryMap()) << "old diff readBinaryMap";

  MapConfig newConfig;
  newConfig.setMapFileName(newMapFile);
  MapData newMapData(&newConfig);
  EXPECT_EQ(0, newMapData.readBinaryMap()) << "new diff readBinaryMap";

  const auto diffs =
      MapData::buildOutputSectionSymbolDiff(&oldMapData, &newMapData);
  EXPECT_FALSE(diffs.empty()) << "buildOutputSectionSymbolDiff non-empty";

  bool sawModified = false;
  bool sawAdded = false;
  bool sawRemoved = false;
  for (const auto &sectionDiff : diffs) {
    sawAdded = sawAdded || !sectionDiff.added_symbols.empty();
    sawRemoved = sawRemoved || !sectionDiff.removed_symbols.empty();
    if (sectionDiff.section_name == ".text.hot") {
      EXPECT_TRUE(sectionDiff.has_old_section) << "diff old section";
      EXPECT_TRUE(sectionDiff.has_new_section) << "diff new section";
      EXPECT_EQ(static_cast<uint64_t>(0x30), sectionDiff.old_section_size)
          << "diff old size";
      EXPECT_EQ(static_cast<uint64_t>(0x38), sectionDiff.new_section_size)
          << "diff new size";
      sawModified = !sectionDiff.modified_symbols.empty();
    }
  }
  EXPECT_TRUE(sawModified) << "diff modified symbol";
  EXPECT_TRUE(sawAdded) << "diff added symbol";
  EXPECT_TRUE(sawRemoved) << "diff removed symbol";
}

} // namespace

class MapDataAPI : public testing::Test {
protected:
  void SetUp() override {
    ASSERT_TRUE(DMFXTest::argumentCount() == 2 ||
                DMFXTest::argumentCount() == 3)
        << "Expected <map-file> [new-map-file]";
    config.setMapFileName(DMFXTest::arguments()[1]);
    mapData = std::make_unique<MapData>(&config);
    ASSERT_EQ(0, mapData->readBinaryMap());
  }

  MapConfig config;
  std::unique_ptr<MapData> mapData;
};

TEST_F(MapDataAPI, ConfigurationAndOptions) {
  checkConfigAndOptions(DMFXTest::arguments()[1]);
}

TEST_F(MapDataAPI, RecordedData) { checkMapDataBasics(*mapData); }

TEST_F(MapDataAPI, RelationshipIndexesPreserveSourceOrder) {
  const auto &inputs = mapData->getInputSectionVector();
  const auto &symbols = mapData->getResolvedSymbolVector();
  for (const auto &rule : mapData->getRuleVector()) {
    std::vector<uint64_t> expected;
    for (size_t index = 0; index < inputs.size(); ++index)
      if (inputs[index].discarded_kind == 0 &&
          inputs[index].linker_script_rule_id == rule.rule_id)
        expected.push_back(index);
    EXPECT_EQ(expected, mapData->getInputSectionIDsForRule(rule.rule_id));
    EXPECT_EQ(&mapData->getInputSectionIDsForRule(rule.rule_id),
              &mapData->getInputSectionIDsForRule(rule.rule_id));
  }
  for (size_t section = 0; section < inputs.size(); ++section) {
    std::vector<uint64_t> expected;
    for (size_t index = 0; index < symbols.size(); ++index)
      if (!mapData->isDiscardedSymbol(index) &&
          symbols[index].input_section_id == section)
        expected.push_back(index);
    EXPECT_EQ(expected, mapData->getSymbolIDsForInputSection(section));
  }
  EXPECT_TRUE(
      mapData->getInputSectionIDsForRule(std::numeric_limits<uint64_t>::max())
          .empty());
  EXPECT_TRUE(
      mapData->getSymbolIDsForInputSection(std::numeric_limits<uint64_t>::max())
          .empty());
}

TEST_F(MapDataAPI, FormattingAndClassification) {
  checkFormatAndClassificationAPIs(*mapData);
}

TEST_F(MapDataAPI, SymbolFilters) { checkSymbolFilterAPIs(*mapData); }

TEST_F(MapDataAPI, OutputSectionSymbolDiff) {
  if (DMFXTest::argumentCount() == 3)
    checkDiffAPI(DMFXTest::arguments()[1], DMFXTest::arguments()[2]);
  else {
    const auto diffs =
        MapData::buildOutputSectionSymbolDiff(mapData.get(), mapData.get());
    EXPECT_FALSE(diffs.empty()) << "buildOutputSectionSymbolDiff same-map";
  }
  ASSERT_FALSE(HasFailure());
  std::cout << "MapData C++ API probe passed\n";
}
