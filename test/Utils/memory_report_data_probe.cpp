// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>
#include <dm/Core/MemoryReportData.h>

#include <algorithm>
#include <limits>
#include <memory>

namespace {

class MemoryReports : public testing::Test {
protected:
  void SetUp() override {
    ASSERT_EQ(2, DMFXTest::argumentCount());
    Config.setMapFileName(DMFXTest::arguments()[1]);
    Data = std::make_unique<DMFX::MapData>(&Config);
    ASSERT_EQ(0, Data->readBinaryMap());
    Report = std::make_unique<DMFX::MemoryReportData>(Data.get());
  }

  DMFX::MapConfig Config;
  std::unique_ptr<DMFX::MapData> Data;
  std::unique_ptr<DMFX::MemoryReportData> Report;
};

TEST_F(MemoryReports, RegionTotalsAndTypes) {
  ASSERT_TRUE(Report->hasData());
  ASSERT_EQ(7u, Report->getRegions().size());
  const auto &ram = Report->getRegions()[0];
  EXPECT_EQ("RAM <&>", ram.name);
  EXPECT_EQ("(rw)", ram.attributes);
  EXPECT_EQ(0x1000u, ram.origin);
  EXPECT_EQ(256u, ram.length);
  EXPECT_EQ(68u, ram.usedBytes);
  EXPECT_EQ(188u, ram.freeBytes);
  EXPECT_EQ(0u, ram.overflowBytes);
  EXPECT_EQ(36u, ram.sizeByType.at("Code"));
  EXPECT_EQ(20u, ram.sizeByType.at("Data"));
  EXPECT_EQ(8u, ram.sizeByType.at("BSS"));
  EXPECT_EQ(4u, ram.sizeByType.at("Read Only"));
  EXPECT_EQ(8u, ram.sections.size());
  EXPECT_EQ(1u, ram.unavailableAddressCount);
  const auto &flash = Report->getRegions()[1];
  EXPECT_EQ(24u, flash.usedBytes);
  EXPECT_EQ(232u, flash.freeBytes);
  EXPECT_EQ(2u, flash.sections.size());
  EXPECT_EQ(16u, flash.sizeByType.at("Data"));
  EXPECT_EQ(8u, flash.sizeByType.at("Read Only"));
  EXPECT_EQ(0u, Report->getRegions()[2].usedBytes);
  EXPECT_EQ(0u, Report->getRegions()[2].freeBytes);
}

TEST_F(MemoryReports, DuplicateRegionsRemapSectionIDs) {
  const auto &regions = Data->getMemoryRegionVector();
  ASSERT_EQ(8u, regions.size());
  EXPECT_EQ(0u, regions[0].memory_region_name_id);
  const auto &mapFile = Data->getMapFile();
  EXPECT_EQ(&mapFile.memoryRegions, &regions);
  ASSERT_GE(mapFile.outputSections.size(), 3u);
  EXPECT_EQ(1u, mapFile.outputSections[1].memory_region_vma_id);
  EXPECT_EQ(1u, mapFile.outputSections[1].memory_region_lma_id);
  EXPECT_EQ(1u, mapFile.outputSections[2].memory_region_vma_id);
  EXPECT_EQ(2u, mapFile.outputSections[2].memory_region_lma_id);
  EXPECT_EQ("VMA / LMA", Report->getRegions()[0].sections[0].mapping);
  EXPECT_EQ(68u, Report->getRegions()[0].usedBytes);
  EXPECT_EQ(24u, Report->getRegions()[1].usedBytes);
}

TEST_F(MemoryReports, RuntimeLoadAndMetadata) {
  const auto &ram = Report->getRegions()[0];
  EXPECT_EQ("VMA / LMA", ram.sections[0].mapping);
  EXPECT_EQ("VMA", ram.sections[1].mapping);
  EXPECT_EQ("LMA", Report->getRegions()[1].sections[0].mapping);
  const auto debug = std::find_if(
      ram.sections.begin(), ram.sections.end(),
      [](const auto &section) { return section.name == ".debug_info"; });
  ASSERT_NE(ram.sections.end(), debug);
  EXPECT_FALSE(debug->consumesMemory);
  const auto &loadSections = Report->getRegions()[1].sections;
  EXPECT_TRUE(std::none_of(
      loadSections.begin(), loadSections.end(), [](const auto &section) {
        return section.name == ".bss" || section.name == ".noload";
      }));
}

TEST_F(MemoryReports, UnmappedAndOverflow) {
  ASSERT_EQ(3u, Report->getUnmappedSections().size());
  EXPECT_EQ(".invalid_region", Report->getUnmappedSections()[0].name);
  EXPECT_EQ(".unmapped", Report->getUnmappedSections()[1].name);
  EXPECT_EQ(".ambiguous", Report->getUnmappedSections()[2].name);
  const auto &overflow = Report->getRegions()[3];
  EXPECT_EQ(28u, overflow.usedBytes);
  EXPECT_EQ(0u, overflow.freeBytes);
  EXPECT_EQ(12u, overflow.overflowBytes);
  EXPECT_FALSE(overflow.totalOverflow);
  const auto &wide = Report->getRegions()[4];
  EXPECT_EQ(std::numeric_limits<uint64_t>::max(), wide.usedBytes);
  EXPECT_EQ(0u, wide.freeBytes);
  EXPECT_TRUE(wide.totalOverflow);
}

TEST_F(MemoryReports, ReprepareClearsOldData) {
  ASSERT_TRUE(Report->prepareData());
  ASSERT_TRUE(Report->prepareData());
  EXPECT_EQ(68u, Report->getRegions()[0].usedBytes);
  EXPECT_EQ(3u, Report->getUnmappedSections().size());
  EXPECT_EQ(32u, Report->getRegions()[0].sizeByInput.at(2));
}

TEST_F(MemoryReports, InputContributionsFollowRegionMappings) {
  const auto &regions = Report->getRegions();
  EXPECT_EQ(32u, regions[0].sizeByInput.at(2));
  EXPECT_EQ(28u, regions[0].sizeByInput.at(3));
  EXPECT_EQ(16u, regions[1].sizeByInput.at(2));
  EXPECT_EQ(4u, regions[1].sizeByInput.at(3));
  EXPECT_TRUE(regions[2].sizeByInput.empty());
  EXPECT_EQ(28u, regions[3].sizeByInput.at(3));
  EXPECT_EQ(std::numeric_limits<uint64_t>::max(), regions[4].sizeByInput.at(2));
  EXPECT_TRUE(regions[5].sizeByInput.empty());
  EXPECT_TRUE(regions[6].sizeByInput.empty());
  for (const auto &region : regions) {
    EXPECT_EQ(0u, region.sizeByInput.count(0));
    EXPECT_EQ(0u, region.sizeByInput.count(4));
    EXPECT_EQ(0u, region.sizeByInput.count(99));
  }
}

TEST(MemoryReportData, MissingData) {
  DMFX::MemoryReportData report(nullptr);
  EXPECT_FALSE(report.hasData());
  EXPECT_FALSE(report.prepareData());
  EXPECT_TRUE(report.getRegions().empty());
  EXPECT_TRUE(report.getUnmappedSections().empty());
}

} // namespace
