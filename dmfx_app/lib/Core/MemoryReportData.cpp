// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include <dm/Core/MapData.h>
#include <dm/Core/MemoryReportData.h>

#include <limits>
#include <unordered_map>

namespace DMFX {
namespace {

bool contains(const MemoryReportData::Region &region, uint64_t address,
              uint64_t size) {
  if (address < region.origin)
    return false;
  const uint64_t offset = address - region.origin;
  return offset <= region.length && size <= region.length - offset;
}

void addBytes(uint64_t &total, uint64_t size, bool &overflow) {
  if (size > std::numeric_limits<uint64_t>::max() - total) {
    total = std::numeric_limits<uint64_t>::max();
    overflow = true;
  } else {
    total += size;
  }
}

} // namespace

MemoryReportData::MemoryReportData(const MapData *mapData) : Data(mapData) {
  prepareData();
}

bool MemoryReportData::prepareData() {
  Regions.clear();
  UnmappedSections.clear();
  if (!Data)
    return false;

  std::unordered_map<uint32_t, size_t> regionIndices;
  const auto &memoryRegions = Data->getMemoryRegionVector();
  for (size_t index = 1; index < memoryRegions.size(); ++index) {
    const auto &memoryRegion = memoryRegions[index];
    Region region;
    region.id = static_cast<uint32_t>(index);
    region.name = Data->getStringFromId(memoryRegion.memory_region_name_id);
    if (region.name.empty())
      region.name = "Unnamed region " + std::to_string(index);
    region.attributes = Data->getStringFromId(memoryRegion.attributes_id);
    region.origin = memoryRegion.origin;
    region.length = memoryRegion.length;
    regionIndices.emplace(region.id, Regions.size());
    Regions.push_back(region);
  }

  auto findRegion = [&](uint32_t id, uint64_t address,
                        uint64_t size) -> Region * {
    if (id != 0) {
      const auto found = regionIndices.find(id);
      return found == regionIndices.end() ? nullptr : &Regions[found->second];
    }
    Region *candidate = nullptr;
    for (auto &region : Regions) {
      if (!contains(region, address, size))
        continue;
      if (candidate)
        return nullptr;
      candidate = &region;
    }
    return candidate;
  };

  auto addSection = [&](Region *region, Section section, uint64_t address) {
    if (!region) {
      if (section.consumesMemory && section.size != 0)
        UnmappedSections.push_back(section);
      return;
    }
    section.addressInRegion = contains(*region, address, section.size);
    region->sections.push_back(section);
    if (!section.consumesMemory)
      return;
    addBytes(region->usedBytes, section.size, region->totalOverflow);
    addBytes(region->sizeByType[section.type], section.size,
             region->totalOverflow);
    if (section.size != 0 && !section.addressInRegion)
      ++region->unavailableAddressCount;
  };

  const auto &outputSections = Data->getOutputSectionVector();
  for (size_t index = 0; index < outputSections.size(); ++index) {
    const auto *output = outputSections[index];
    if (!output || output->output_section_type == 0)
      continue;
    Section section;
    section.id = index;
    section.name = Data->getOutputSectionName(*output);
    section.type = Data->getSectionTypeString(Data->getSectionType(*output));
    section.virtualAddress = output->virtual_address;
    section.physicalAddress = output->physical_address;
    section.size = output->output_section_size;
    section.consumesMemory = (output->output_section_permissions & 2) != 0;
    const bool hasLoadImage =
        section.consumesMemory && output->output_section_type != 8 &&
        output->section_desc_type != MapData::OutputSection::NOLOAD &&
        output->section_desc_type != MapData::OutputSection::UNINIT;
    Region *runtimeRegion = findRegion(output->memory_region_vma_id,
                                       section.virtualAddress, section.size);
    Region *loadRegion = nullptr;
    if (hasLoadImage && (output->memory_region_lma_id != 0 || output->has_lma))
      loadRegion = findRegion(output->memory_region_lma_id,
                              section.physicalAddress, section.size);
    if (loadRegion && loadRegion == runtimeRegion &&
        section.virtualAddress == section.physicalAddress) {
      section.mapping = "VMA / LMA";
      addSection(runtimeRegion, section, section.virtualAddress);
    } else {
      section.mapping = "VMA";
      addSection(runtimeRegion, section, section.virtualAddress);
      if (hasLoadImage &&
          (output->memory_region_lma_id != 0 || output->has_lma)) {
        section.mapping = "LMA";
        addSection(loadRegion, section, section.physicalAddress);
      }
    }
  }

  std::unordered_map<uint64_t, std::vector<size_t>> regionsByOutput;
  for (size_t index = 0; index < Regions.size(); ++index)
    for (const auto &section : Regions[index].sections)
      if (section.consumesMemory)
        regionsByOutput[section.id].push_back(index);
  for (const auto &section : Data->getInputSectionVector()) {
    if (section.discarded_kind != 0 || (section.elf_section_flag & 2) == 0 ||
        section.input_file_id == 0 ||
        section.input_file_id >= Data->getInputTableVector().size())
      continue;
    const auto found = regionsByOutput.find(section.output_section_id);
    if (found == regionsByOutput.end())
      continue;
    for (const auto index : found->second) {
      bool overflow = false;
      addBytes(Regions[index].sizeByInput[section.input_file_id],
               section.section_size, overflow);
    }
  }

  for (auto &region : Regions) {
    region.freeBytes =
        region.usedBytes < region.length ? region.length - region.usedBytes : 0;
    region.overflowBytes =
        region.usedBytes > region.length ? region.usedBytes - region.length : 0;
  }
  return hasData();
}

bool MemoryReportData::hasData() const { return !Regions.empty(); }

const std::vector<MemoryReportData::Region> &
MemoryReportData::getRegions() const {
  return Regions;
}

const std::vector<MemoryReportData::Section> &
MemoryReportData::getUnmappedSections() const {
  return UnmappedSections;
}

} // namespace DMFX
