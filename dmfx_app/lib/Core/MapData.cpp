//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QDebug>
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <dm/Config/MapConfig.h>
#include <dm/Core/LLVMArchiveReader.h>
#include <dm/Core/LLVMELFReader.h>
#include <dm/Core/MapData.h>
#include <dm/Support/MsgHandler.h>
#include <dm/Support/Util.h>
#include <dm/Support/elf.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <unordered_set>

using namespace DMFX;

namespace {

uint32_t saturateToUInt32(uint64_t value) {
  if (value > std::numeric_limits<uint32_t>::max())
    return std::numeric_limits<uint32_t>::max();
  return static_cast<uint32_t>(value);
}

void deduplicateMemoryRegions(DMFX::MapData::MapFile &mapFile) {
  if (mapFile.memoryRegions.empty())
    return;

  using RegionKey = std::tuple<std::string, uint64_t, uint64_t, std::string>;
  std::map<RegionKey, uint32_t> regionIDs;
  std::vector<DMFX::MapData::MemoryRegion> regions{mapFile.memoryRegions[0]};
  std::vector<uint32_t> remappedIDs(mapFile.memoryRegions.size(), 0);
  for (size_t index = 1; index < mapFile.memoryRegions.size(); ++index) {
    const auto &region = mapFile.memoryRegions[index];
    const RegionKey key{mapFile.strings[region.memory_region_name_id],
                        region.origin, region.length,
                        mapFile.strings[region.attributes_id]};
    const auto inserted =
        regionIDs.emplace(key, static_cast<uint32_t>(regions.size()));
    remappedIDs[index] = inserted.first->second;
    if (inserted.second)
      regions.push_back(region);
  }
  for (auto &section : mapFile.outputSections) {
    if (section.memory_region_vma_id < remappedIDs.size())
      section.memory_region_vma_id = remappedIDs[section.memory_region_vma_id];
    if (section.memory_region_lma_id < remappedIDs.size())
      section.memory_region_lma_id = remappedIDs[section.memory_region_lma_id];
  }
  mapFile.memoryRegions = std::move(regions);
}

template <typename Container, typename IndexType>
const typename Container::value_type *getAtOrNull(const Container &container,
                                                  IndexType index) {
  const auto containerIndex = static_cast<size_t>(index);
  if (containerIndex < container.size())
    return &container[containerIndex];
  return nullptr;
}

template <typename ValueType>
void setIfMissing(ValueType &target, ValueType candidate) {
  if (target == 0 && candidate != 0)
    target = candidate;
}

void setIfMissingSaturated(uint32_t &target, uint64_t candidate) {
  if (target == 0 && candidate != 0)
    target = saturateToUInt32(candidate);
}

bool hasSuffix(const std::string &value, const std::string &suffix) {
  if (value.size() < suffix.size())
    return false;
  return value.compare(value.size() - suffix.size(), suffix.size(), suffix) ==
         0;
}

bool hasArchiveSuffix(const std::string &value) {
  return hasSuffix(value, ".a") || hasSuffix(value, ".A");
}

bool hasArchitectureName(std::string_view architecture, std::string_view name) {
  return std::search(architecture.begin(), architecture.end(), name.begin(),
                     name.end(), [](char left, char right) {
                       return std::tolower(static_cast<unsigned char>(left)) ==
                              std::tolower(static_cast<unsigned char>(right));
                     }) != architecture.end();
}

struct LegacyMapFile {
  DMFX::MapData::MapHeader header;
  std::vector<std::string> strings;
  std::vector<DMFX::MapData::OutputSection> outputSections;
  std::vector<DMFX::MapData::Rule> rules;
  std::vector<DMFX::MapData::Segment> segments;
  std::vector<DMFX::MapData::OutputSectionPadding> outputSectionPaddings;
  std::vector<DMFX::MapData::InputTable> inputTableRecords;
  std::vector<DMFX::MapData::InputSection> inputSections;
  std::vector<DMFX::MapData::Fragment> fragments;
  std::vector<DMFX::MapData::Symbol> resolvedSymbols;
  std::vector<DMFX::MapData::CommonSymbol> commonSymbols;
  std::vector<DMFX::MapData::Trampoline> trampolines;
  DMFX::MapData::ELFTypes elfTypes;

  template <typename S> void serialize(S &s) {
    s.object(header);
    BinarySchema::serializeStringVectorWithMaxElements(s, strings);
    BinarySchema::serializeObjectVectorWithMaxElements(s, outputSections);
    BinarySchema::serializeObjectVectorWithMaxElements(s, rules);
    BinarySchema::serializeObjectVectorWithMaxElements(s, segments);
    BinarySchema::serializeObjectVectorWithMaxElements(s,
                                                       outputSectionPaddings);
    BinarySchema::serializeObjectVectorWithMaxElements(s, inputTableRecords);
    BinarySchema::serializeObjectVectorWithMaxElements(s, inputSections);
    BinarySchema::serializeObjectVectorWithMaxElements(s, fragments);
    BinarySchema::serializeObjectVectorWithMaxElements(s, resolvedSymbols);
    BinarySchema::serializeObjectVectorWithMaxElements(s, commonSymbols);
    BinarySchema::serializeObjectVectorWithMaxElements(s, trampolines);
    s.object(elfTypes);
  }
};

void assignLegacyMapFile(LegacyMapFile &&legacyMap,
                         DMFX::MapData::MapFile &mapFile) {
  mapFile.header = std::move(legacyMap.header);
  mapFile.strings = std::move(legacyMap.strings);
  mapFile.outputSections = std::move(legacyMap.outputSections);
  mapFile.rules = std::move(legacyMap.rules);
  mapFile.segments = std::move(legacyMap.segments);
  mapFile.outputSectionPaddings = std::move(legacyMap.outputSectionPaddings);
  mapFile.inputTableRecords = std::move(legacyMap.inputTableRecords);
  mapFile.inputSections = std::move(legacyMap.inputSections);
  mapFile.fragments = std::move(legacyMap.fragments);
  mapFile.resolvedSymbols = std::move(legacyMap.resolvedSymbols);
  mapFile.commonSymbols = std::move(legacyMap.commonSymbols);
  mapFile.trampolines = std::move(legacyMap.trampolines);
  mapFile.linkerScriptFiles.clear();
  mapFile.elfTypes = std::move(legacyMap.elfTypes);
}

bool validateBinaryMapFile(const DMFX::MapData::MapFile &mapFile) {
  const size_t stringCount = mapFile.strings.size();
  const size_t outputSectionCount = mapFile.outputSections.size();
  const size_t segmentCount = mapFile.segments.size();
  const size_t paddingCount = mapFile.outputSectionPaddings.size();
  const size_t inputTableCount = mapFile.inputTableRecords.size();
  const size_t inputSectionCount = mapFile.inputSections.size();
  const size_t fragmentCount = mapFile.fragments.size();
  const size_t resolvedSymbolCount = mapFile.resolvedSymbols.size();
  const size_t commonSymbolCount = mapFile.commonSymbols.size();
  const size_t trampolineCount = mapFile.trampolines.size();
  const size_t linkerScriptFileCount = mapFile.linkerScriptFiles.size();
  const size_t ruleCount = mapFile.rules.size();
  const size_t memoryRegionCount = mapFile.memoryRegions.size();

  if (stringCount == 0 &&
      (outputSectionCount != 0 || segmentCount != 0 || paddingCount != 0 ||
       inputTableCount != 0 || inputSectionCount != 0 || fragmentCount != 0 ||
       resolvedSymbolCount != 0 || commonSymbolCount != 0 ||
       trampolineCount != 0 || linkerScriptFileCount != 0)) {
    return false;
  }

  auto isStringIDValid = [stringCount](uint64_t id) {
    return id < stringCount;
  };
  auto isStringIDOptionalAndValid = [stringCount](uint64_t id) {
    return id == 0 || id < stringCount;
  };
  auto isOutputSectionIDValid = [outputSectionCount](uint64_t id) {
    return id < outputSectionCount;
  };
  auto isSegmentIDValid = [segmentCount](uint64_t id) {
    return id < segmentCount;
  };
  auto isInputFileIDValid = [inputTableCount](uint64_t id) {
    return id < inputTableCount;
  };
  auto isInputSectionIDValid = [inputSectionCount](uint64_t id) {
    return id < inputSectionCount;
  };
  auto isResolvedSymbolIDValid = [resolvedSymbolCount](uint64_t id) {
    return id < resolvedSymbolCount;
  };
  auto isRuleIDValid = [ruleCount](uint64_t id) { return id < ruleCount; };
  auto isMemoryRegionIDValid = [memoryRegionCount](uint64_t id) {
    return id == 0 || id < memoryRegionCount;
  };

  if (mapFile.header.entry_symbol_id != 0 &&
      !isResolvedSymbolIDValid(mapFile.header.entry_symbol_id))
    return false;

  for (const auto &region : mapFile.memoryRegions) {
    if (!isStringIDValid(region.memory_region_name_id) ||
        !isStringIDValid(region.attributes_id))
      return false;
  }

  for (size_t index = 0; index < mapFile.rules.size(); ++index) {
    const auto &rule = mapFile.rules[index];
    if (rule.rule_id != index ||
        (rule.output_section_id != 0 &&
         !isOutputSectionIDValid(rule.output_section_id)) ||
        !isStringIDValid(rule.rule_string_id))
      return false;
  }

  for (const auto &section : mapFile.outputSections) {
    if (!isStringIDValid(section.output_section_name_id) ||
        !isMemoryRegionIDValid(section.memory_region_vma_id) ||
        !isMemoryRegionIDValid(section.memory_region_lma_id))
      return false;
    for (const auto segmentID : section.segment_id) {
      if (!isSegmentIDValid(segmentID))
        return false;
    }
    for (const auto ruleID : section.rule_id) {
      if (!isRuleIDValid(ruleID))
        return false;
    }
  }

  for (const auto &segment : mapFile.segments) {
    if (!isStringIDOptionalAndValid(segment.segment_name_id))
      return false;
    for (const auto outputSectionID : segment.output_section_id) {
      if (!isOutputSectionIDValid(outputSectionID))
        return false;
    }
  }

  for (const auto &padding : mapFile.outputSectionPaddings) {
    if (!isOutputSectionIDValid(padding.output_section_id))
      return false;
  }

  for (const auto &inputTable : mapFile.inputTableRecords) {
    if (!isStringIDOptionalAndValid(inputTable.member_or_object_file_id))
      return false;
    if (!isStringIDOptionalAndValid(inputTable.archive_file_entry_id))
      return false;
  }

  for (const auto &inputSection : mapFile.inputSections) {
    if (!isInputFileIDValid(inputSection.input_file_id))
      return false;
    if (!isOutputSectionIDValid(inputSection.output_section_id))
      return false;
    // input_section_id is a string-table ID (uint64 in the schema).
    if (!isStringIDValid(inputSection.input_section_id))
      return false;
    if (inputSection.linker_script_rule_id != 0 &&
        !isRuleIDValid(inputSection.linker_script_rule_id))
      return false;
  }

  for (const auto &fragment : mapFile.fragments) {
    if (!isInputSectionIDValid(fragment.fragment_owning_section_id))
      return false;
  }

  for (const auto &symbol : mapFile.resolvedSymbols) {
    if (!isStringIDValid(symbol.symbol_name_id))
      return false;
    if (!isInputFileIDValid(symbol.input_file_id))
      return false;
    if (symbol.input_section_id != 0 &&
        !isInputSectionIDValid(symbol.input_section_id))
      return false;
  }

  for (const auto &commonSymbol : mapFile.commonSymbols) {
    if (!isStringIDValid(commonSymbol.common_symbol_id))
      return false;
    if (!isOutputSectionIDValid(commonSymbol.output_section_id))
      return false;
    if (!isInputFileIDValid(commonSymbol.input_file_id))
      return false;
    if (!isResolvedSymbolIDValid(commonSymbol.resolved_symbol_id))
      return false;
  }

  for (const auto &trampoline : mapFile.trampolines) {
    if (!isResolvedSymbolIDValid(trampoline.trampoline_symbol_id))
      return false;
    if (!isResolvedSymbolIDValid(trampoline.target_symbol_id))
      return false;
    if (!isOutputSectionIDValid(trampoline.output_section_id))
      return false;
  }

  for (size_t fileID = 0; fileID < mapFile.linkerScriptFiles.size(); ++fileID) {
    if (mapFile.linkerScriptFiles[fileID].file_id != fileID)
      return false;
  }

  return true;
}

std::string stripSuffix(const std::string &value, const std::string &suffix) {
  if (!hasSuffix(value, suffix))
    return value;
  return value.substr(0, value.size() - suffix.size());
}

std::string joinFlagNames(const std::vector<std::string> &flags) {
  std::string flagString;
  for (size_t index = 0; index < flags.size(); ++index) {
    if (index != 0)
      flagString += " ";
    flagString += flags[index];
  }
  return flagString;
}

void addCandidatePath(std::vector<std::string> &candidates,
                      const std::string &candidate) {
  if (candidate.empty())
    return;
  if (std::find(candidates.begin(), candidates.end(), candidate) ==
      candidates.end())
    candidates.push_back(candidate);
}

std::vector<std::string> buildBinaryCandidates(const std::string &filename) {
  std::vector<std::string> candidates;
  addCandidatePath(candidates, filename);

  if (hasSuffix(filename, ".elf")) {
    const auto baseName = stripSuffix(filename, ".elf");
    addCandidatePath(candidates, baseName + ".bin");
  } else if (!hasSuffix(filename, ".bin")) {
    addCandidatePath(candidates, filename + ".bin");
  }

  return candidates;
}

std::vector<std::string>
buildCompanionBinaryCandidates(const std::string &filename) {
  std::vector<std::string> candidates;
  if (hasSuffix(filename, ".elf"))
    addCandidatePath(candidates, stripSuffix(filename, ".elf") + ".bin");
  else
    addCandidatePath(candidates, filename + ".bin");
  return candidates;
}

std::vector<std::string> buildELFCandidates(const std::string &filename) {
  std::vector<std::string> candidates;
  addCandidatePath(candidates, filename);

  if (hasSuffix(filename, ".bin")) {
    const auto baseName = stripSuffix(filename, ".bin");
    addCandidatePath(candidates, baseName);
    addCandidatePath(candidates, baseName + ".elf");
  } else if (hasSuffix(filename, ".elf")) {
    addCandidatePath(candidates, stripSuffix(filename, ".elf"));
  } else {
    addCandidatePath(candidates, filename + ".elf");
  }

  return candidates;
}

std::vector<std::string> buildArchiveCandidates(const std::string &filename) {
  std::vector<std::string> candidates;
  addCandidatePath(candidates, filename);

  if (hasSuffix(filename, ".bin")) {
    const auto baseName = stripSuffix(filename, ".bin");
    addCandidatePath(candidates, baseName);
    addCandidatePath(candidates, baseName + ".a");
  } else if (!hasSuffix(filename, ".a")) {
    addCandidatePath(candidates, filename + ".a");
  }

  return candidates;
}

bool isAllocatedArchiveSection(const ArchiveSectionInfo &section) {
  if (section.section_name.empty())
    return false;
  if (section.section_size == 0)
    return false;
  return (section.section_flags & SHF_ALLOC) != 0;
}

uint32_t symbolBindingFromELF(uint32_t binding) {
  constexpr uint32_t ELF_STB_LOCAL = 0;
  constexpr uint32_t ELF_STB_GLOBAL = 1;
  constexpr uint32_t ELF_STB_WEAK = 2;
  switch (binding) {
  case ELF_STB_GLOBAL:
    return 0;
  case ELF_STB_WEAK:
    return 1;
  case ELF_STB_LOCAL:
    return 2;
  default:
    return 0;
  }
}

void setSymbolTypeFlagsFromELFType(DMFX::MapData::Symbol &symbol,
                                   uint32_t type) {
  constexpr uint32_t ELF_STT_NOTYPE = 0;
  constexpr uint32_t ELF_STT_OBJECT = 1;
  constexpr uint32_t ELF_STT_FUNC = 2;
  constexpr uint32_t ELF_STT_SECTION = 3;
  constexpr uint32_t ELF_STT_FILE = 4;
  constexpr uint32_t ELF_STT_COMMON = 5;
  symbol.is_common = type == ELF_STT_COMMON;
  symbol.is_no_type = type == ELF_STT_NOTYPE;
  symbol.is_object_type = type == ELF_STT_OBJECT;
  symbol.is_function_type = type == ELF_STT_FUNC;
  symbol.is_section_type = type == ELF_STT_SECTION;
  symbol.is_file_type = type == ELF_STT_FILE;
}

std::string_view normalizeSectionName(std::string_view sectionName) {
  if (!sectionName.empty() && sectionName.front() == '.')
    return sectionName.substr(1);
  return sectionName;
}

bool sectionNamesMatch(std::string_view lhs, std::string_view rhs) {
  return normalizeSectionName(lhs) == normalizeSectionName(rhs);
}

bool isDebugSectionName(std::string_view sectionName) {
  return normalizeSectionName(sectionName).rfind("debug", 0) == 0;
}

DMFX::MapData::OutputSectionELFInfo
makeELFOutputSectionInfo(const DMFX::MapData::OutputSection &section,
                         const std::vector<std::string> &strings) {
  DMFX::MapData::OutputSectionELFInfo sectionInfo{};
  if (const auto *sectionName =
          getAtOrNull(strings, section.output_section_name_id))
    sectionInfo.name = *sectionName;

  sectionInfo.index = section.output_elf_section_id;
  sectionInfo.virtual_address = section.virtual_address;
  sectionInfo.output_section_offset = section.output_section_offset;
  sectionInfo.output_section_size = section.output_section_size;
  sectionInfo.output_section_permissions = section.output_section_permissions;
  sectionInfo.output_section_alignment = section.output_section_alignment;
  sectionInfo.entry_size = section.entry_size;
  sectionInfo.output_section_type = section.output_section_type;
  sectionInfo.link_index = section.link_index;
  sectionInfo.section_info = section.section_info;
  return sectionInfo;
}

DMFX::MapData::OutputSectionELFInfo
makeELFOutputSectionInfo(const DMFX::ELFOutputSectionInfo &section) {
  DMFX::MapData::OutputSectionELFInfo sectionInfo{};
  sectionInfo.name = section.name;
  sectionInfo.index = section.index;
  sectionInfo.virtual_address = section.virtual_address;
  sectionInfo.output_section_offset = section.output_section_offset;
  sectionInfo.output_section_size = section.output_section_size;
  sectionInfo.output_section_permissions = section.output_section_permissions;
  sectionInfo.output_section_alignment = section.output_section_alignment;
  sectionInfo.entry_size = section.entry_size;
  sectionInfo.output_section_type = section.output_section_type;
  sectionInfo.link_index = section.link_index;
  sectionInfo.section_info = section.section_info;
  return sectionInfo;
}

DMFX::MapData::OutputSection
makeOutputSectionFromELFInfo(const DMFX::MapData::OutputSectionELFInfo &section,
                             uint32_t sectionNameId) {
  DMFX::MapData::OutputSection outputSection{};
  outputSection.output_section_name_id = sectionNameId;
  outputSection.virtual_address = section.virtual_address;
  outputSection.output_section_offset = section.output_section_offset;
  outputSection.physical_address = section.virtual_address;
  outputSection.output_section_alignment =
      saturateToUInt32(section.output_section_alignment);
  outputSection.output_section_size = section.output_section_size;
  outputSection.output_section_type = section.output_section_type;
  outputSection.output_section_permissions =
      saturateToUInt32(section.output_section_permissions);
  outputSection.section_desc_type = DMFX::MapData::OutputSection::DEFAULT_TYPE;
  outputSection.has_flag = true;
  outputSection.has_lma = false;
  outputSection.has_vma = true;
  outputSection.has_alignment = true;
  outputSection.has_sub_alignment = false;
  outputSection.has_plugin = false;
  outputSection.constraint = DMFX::MapData::OutputSection::NO_CONSTRAINT;
  outputSection.has_region = false;
  outputSection.has_lma_region = false;
  outputSection.has_phdrs = false;
  outputSection.has_fill_expr = false;
  outputSection.output_elf_section_id = section.index;
  outputSection.entry_size = saturateToUInt32(section.entry_size);
  outputSection.unmatched_count = 0;
  outputSection.link_index = section.link_index;
  outputSection.section_info = section.section_info;
  outputSection.memory_region_vma_id = 0;
  outputSection.memory_region_lma_id = 0;
  return outputSection;
}

DMFX::MapData::Segment makeSegmentFromELFInfo(
    const DMFX::MapData::ProgramHeaderELFInfo &programHeader) {
  DMFX::MapData::Segment segment{};
  segment.segment_name_id = 0;
  segment.segment_type = programHeader.type;
  segment.virtual_address = programHeader.virtual_address;
  segment.physical_address = programHeader.physical_address;
  segment.segment_offset = programHeader.offset;
  segment.segment_permissions = programHeader.flags;
  segment.segment_file_size = programHeader.file_size;
  segment.segment_memory_size = programHeader.memory_size;
  segment.segment_alignment = programHeader.alignment;
  return segment;
}

DMFX::MapData::SymbolELFInfo
makeELFSymbolInfo(const DMFX::ELFSymbolInfo &symbol) {
  DMFX::MapData::SymbolELFInfo symbolInfo{};
  symbolInfo.index = symbol.index;
  symbolInfo.name = symbol.name;
  symbolInfo.value = symbol.value;
  symbolInfo.size = symbol.size;
  symbolInfo.binding_name = symbol.binding_name;
  symbolInfo.binding = symbol.binding;
  symbolInfo.type_name = symbol.type_name;
  symbolInfo.type = symbol.type;
  symbolInfo.other = symbol.other;
  symbolInfo.section_name = symbol.section_name;
  symbolInfo.section_index = symbol.section_index;
  return symbolInfo;
}

DMFX::MapData::ProgramHeaderELFInfo
makeELFProgramHeaderInfo(const DMFX::ELFProgramHeaderInfo &programHeader) {
  DMFX::MapData::ProgramHeaderELFInfo programHeaderInfo{};
  programHeaderInfo.index = programHeader.index;
  programHeaderInfo.type_name = programHeader.type_name;
  programHeaderInfo.type = programHeader.type;
  programHeaderInfo.offset = programHeader.offset;
  programHeaderInfo.virtual_address = programHeader.virtual_address;
  programHeaderInfo.physical_address = programHeader.physical_address;
  programHeaderInfo.file_size = programHeader.file_size;
  programHeaderInfo.memory_size = programHeader.memory_size;
  programHeaderInfo.flags = programHeader.flags;
  programHeaderInfo.alignment = programHeader.alignment;
  return programHeaderInfo;
}

struct ELFSectionLookups {
  std::unordered_map<uint64_t, const DMFX::MapData::OutputSectionELFInfo *>
      byIndex;
  std::unordered_map<std::string, const DMFX::MapData::OutputSectionELFInfo *>
      byName;
  std::unordered_map<std::string, const DMFX::MapData::OutputSectionELFInfo *>
      byNormalizedName;
};

ELFSectionLookups
buildELFSectionLookups(const std::vector<DMFX::MapData::OutputSectionELFInfo>
                           &elfOutputSectionInfo) {
  ELFSectionLookups lookups;
  lookups.byIndex.reserve(elfOutputSectionInfo.size());
  lookups.byName.reserve(elfOutputSectionInfo.size());
  lookups.byNormalizedName.reserve(elfOutputSectionInfo.size());

  for (const auto &section : elfOutputSectionInfo) {
    lookups.byIndex.emplace(section.index, &section);
    lookups.byName.emplace(section.name, &section);
    lookups.byNormalizedName.emplace(
        std::string(normalizeSectionName(section.name)), &section);
  }

  return lookups;
}

const DMFX::MapData::OutputSectionELFInfo *
findMatchingELFSection(const DMFX::MapData::OutputSection &outputSection,
                       const std::vector<std::string> &strings,
                       const ELFSectionLookups &lookups) {
  const auto *sectionName =
      getAtOrNull(strings, outputSection.output_section_name_id);

  if (outputSection.output_elf_section_id != 0) {
    const auto sectionIt =
        lookups.byIndex.find(outputSection.output_elf_section_id);
    if (sectionIt != lookups.byIndex.end()) {
      const auto *candidate = sectionIt->second;
      if (!sectionName || sectionName->empty() ||
          sectionNamesMatch(*sectionName, candidate->name))
        return candidate;
    }
  }

  if (sectionName && !sectionName->empty()) {
    const auto sectionIt = lookups.byName.find(*sectionName);
    if (sectionIt != lookups.byName.end())
      return sectionIt->second;

    const auto normalizedSectionIt = lookups.byNormalizedName.find(
        std::string(normalizeSectionName(*sectionName)));
    if (normalizedSectionIt != lookups.byNormalizedName.end())
      return normalizedSectionIt->second;
  }

  return nullptr;
}

void fillMissingOutputSectionFields(
    DMFX::MapData::OutputSection &outputSection,
    const DMFX::MapData::OutputSectionELFInfo &elfSection) {
  setIfMissing(outputSection.output_elf_section_id, elfSection.index);
  setIfMissing(outputSection.virtual_address, elfSection.virtual_address);
  setIfMissing(outputSection.output_section_offset,
               elfSection.output_section_offset);
  setIfMissing(outputSection.physical_address, elfSection.virtual_address);
  setIfMissingSaturated(outputSection.output_section_alignment,
                        elfSection.output_section_alignment);
  setIfMissing(outputSection.output_section_size,
               elfSection.output_section_size);
  setIfMissing(outputSection.output_section_type,
               elfSection.output_section_type);
  setIfMissingSaturated(outputSection.output_section_permissions,
                        elfSection.output_section_permissions);
  setIfMissingSaturated(outputSection.entry_size, elfSection.entry_size);
  setIfMissing(outputSection.link_index, elfSection.link_index);
  setIfMissing(outputSection.section_info, elfSection.section_info);
}

const DMFX::MapData::ProgramHeaderELFInfo *findMatchingProgramHeader(
    const DMFX::MapData::Segment &segment,
    const std::vector<DMFX::MapData::ProgramHeaderELFInfo> &programHeaders) {
  for (const auto &programHeader : programHeaders) {
    if (segment.segment_type == programHeader.type &&
        segment.virtual_address == programHeader.virtual_address &&
        segment.segment_offset == programHeader.offset)
      return &programHeader;
  }
  return nullptr;
}

// Mirrors the readelf/bfd "Section to Segment mapping" convention: TLS
// sections (SHF_TLS) are matched only against PT_TLS by address, allocated
// sections are matched against loaded segments by address, and
// non-allocated sections (which have no real virtual address) are matched
// only against non-loaded, file-only segments (e.g. PT_RISCV_ATTRIBUTES,
// PT_NOTE) by file offset.
bool programHeaderContainsOutputSection(
    const DMFX::MapData::ProgramHeaderELFInfo &programHeader,
    uint64_t sectionAddress, uint64_t sectionOffset, uint64_t sectionSize,
    bool sectionIsAlloc, bool sectionIsTLS) {
  if (sectionIsTLS) {
    if (programHeader.type != PT_TLS || programHeader.memory_size == 0)
      return false;
    return sectionAddress >= programHeader.virtual_address &&
           sectionAddress + sectionSize <=
               programHeader.virtual_address + programHeader.memory_size;
  }

  if (sectionIsAlloc) {
    if (programHeader.type == PT_TLS || programHeader.memory_size == 0)
      return false;
    return sectionAddress >= programHeader.virtual_address &&
           sectionAddress + sectionSize <=
               programHeader.virtual_address + programHeader.memory_size;
  }

  if (programHeader.memory_size != 0 || programHeader.file_size == 0)
    return false;
  return sectionOffset >= programHeader.offset &&
         sectionOffset + sectionSize <=
             programHeader.offset + programHeader.file_size;
}

std::string formatSegmentIDList(const std::vector<uint32_t> &ids) {
  std::string result;
  for (uint32_t id : ids) {
    if (!result.empty())
      result += ", ";
    result += std::to_string(id);
  }
  return result;
}

DMFX::MapData::SectionType classifySectionType(uint32_t permissions,
                                               uint32_t type,
                                               std::string_view name) {
  if (type == SHT_RELA || type == SHT_REL)
    return DMFX::MapData::Ignore;
  if ((permissions & SHF_ALLOC) == 0) {
    if (isDebugSectionName(name))
      return DMFX::MapData::Debug;
    return DMFX::MapData::NoAlloc;
  }
  if (permissions & SHF_EXECINSTR)
    return DMFX::MapData::Code;
  if (type == SHT_NOBITS)
    return DMFX::MapData::BSS;
  if (permissions & SHF_WRITE)
    return DMFX::MapData::Data;
  return DMFX::MapData::ReadOnly;
}

} // namespace

DMFX::MapData::MapData(const MapConfig *Config) : Config(Config) {
  // Map file
  Config->getMapFileName();
}

DMFX::MapData::~MapData() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying MapData"
            << "\n";
#endif
}

int DMFX::MapData::readBinaryMap() {
  if (ensureBinaryMapLoaded())
    return 0;
  return 1;
}

const DMFX::MapData::MapFile &DMFX::MapData::getMapFile() const {
  ensureBinaryMapLoaded();
  return MapFileData;
}

bool DMFX::MapData::ensureBinaryMapLoaded() const {
  if (BinaryMapLoaded)
    return BinaryMapLoadSucceeded;

  const std::string mapFilename =
      Config ? Config->getMapFileName() : std::string{};
  const std::string archiveFilename = (Config && Config->hasArchiveFile())
                                          ? Config->getArchiveFileName()
                                          : std::string{};
  const std::string elfFilename = (Config && Config->hasELFFile())
                                      ? Config->getELFFileName()
                                      : std::string{};

  if (mapFilename.empty() && archiveFilename.empty() && elfFilename.empty()) {
    clearBinaryMapData();
    clearELFData();
    BinaryMapLoadSucceeded = false;
    BinaryMapLoaded = true;
    return false;
  }

  clearBinaryMapData();
  clearELFData();

  const bool hasMapInput = !mapFilename.empty();
  const bool hasArchiveInput = !archiveFilename.empty();
  const bool mapLooksLikeArchive = hasMapInput && hasArchiveSuffix(mapFilename);

  bool binaryLoaded = false;
  if (hasMapInput && !mapLooksLikeArchive) {
    for (const auto &candidate : buildBinaryCandidates(mapFilename)) {
      if (readBinaryMapFromFile(candidate)) {
        binaryLoaded = true;
        break;
      }
    }
  } else if (!elfFilename.empty()) {
    for (const auto &candidate : buildCompanionBinaryCandidates(elfFilename)) {
      if (readBinaryMapFromFile(candidate)) {
        binaryLoaded = true;
        break;
      }
    }
  }

  bool elfLoaded = false;
  std::vector<std::string> elfCandidates;
  if (!elfFilename.empty()) {
    for (const auto &candidate : buildELFCandidates(elfFilename))
      addCandidatePath(elfCandidates, candidate);
  }
  if (hasMapInput) {
    for (const auto &candidate : buildELFCandidates(mapFilename))
      addCandidatePath(elfCandidates, candidate);
  }
  if (hasArchiveInput) {
    for (const auto &candidate : buildELFCandidates(archiveFilename))
      addCandidatePath(elfCandidates, candidate);
  }

  for (const auto &candidate : elfCandidates) {
    if (populateFromELF(candidate)) {
      elfLoaded = true;
      break;
    }
  }

  bool archiveLoaded = false;
  std::vector<std::string> archiveCandidates;
  if (hasArchiveInput) {
    for (const auto &candidate : buildArchiveCandidates(archiveFilename))
      addCandidatePath(archiveCandidates, candidate);
  }
  if (hasMapInput) {
    for (const auto &candidate : buildArchiveCandidates(mapFilename))
      addCandidatePath(archiveCandidates, candidate);
  }

  if (!binaryLoaded) {
    for (const auto &candidate : archiveCandidates) {
      if (populateFromArchive(candidate)) {
        archiveLoaded = true;
        binaryLoaded = true;
        break;
      }
    }
  }

  if (elfLoaded && FileType == ELFFileType::Relocatable) {
    clearBinaryMapData();
    populateBinaryMapFromELFData();
    binaryLoaded = true;
  } else if (!binaryLoaded && elfLoaded) {
    populateBinaryMapFromELFData();
    binaryLoaded = true;
  }

  if (binaryLoaded && elfLoaded && FileType != ELFFileType::Relocatable) {
    populateMissingOutputSectionFieldsFromELF();
    populateSegmentOutputSectionMappingFromELF();
  }

  if (binaryLoaded && !elfLoaded && !archiveLoaded) {
    ELFOutputSectionInfo.reserve(MapFileData.outputSections.size());
    for (const auto &section : MapFileData.outputSections)
      ELFOutputSectionInfo.push_back(
          makeELFOutputSectionInfo(section, MapFileData.strings));
  }

  BinaryMapLoadSucceeded = binaryLoaded || elfLoaded || archiveLoaded;

  if (!BinaryMapLoadSucceeded) {
    clearBinaryMapData();
    clearELFData();
  } else {
    rebuildOutputSectionPointers();
  }

  BinaryMapLoaded = true;
  return BinaryMapLoadSucceeded;
}

bool DMFX::MapData::readBinaryMapFromFile(const std::string &filename) const {
  std::ifstream file(filename, std::ios::in | std::ios::binary);
  if (!file.is_open())
    return false;

  file.seekg(0, std::ios::end);
  const auto fileSize = static_cast<std::streamoff>(file.tellg());
  if (fileSize <= 0)
    return false;
  file.seekg(0, std::ios::beg);

  std::array<char, 8> fileMagic{};
  file.read(fileMagic.data(), fileMagic.size());
  const auto magicSize = file.gcount();
  file.clear();
  if (magicSize >= 4 && fileMagic[0] == '\x7f' && fileMagic[1] == 'E' &&
      fileMagic[2] == 'L' && fileMagic[3] == 'F')
    return false;
  if (magicSize >= 8 && (std::string_view(fileMagic.data(), 8) == "!<arch>\n" ||
                         std::string_view(fileMagic.data(), 8) == "!<thin>\n"))
    return false;

  uint64_t payloadSize = static_cast<uint64_t>(fileSize);
  file.seekg(0, std::ios::beg);

  DMFX::MapData::MaxSizes ms{};
  ms.string_size = BinarySchema::DefaultStringSize;
  ms.vector_size = static_cast<uint32_t>(
      std::min<uint64_t>(payloadSize, std::numeric_limits<uint32_t>::max()));

  MapFile loadedMapFile{};
  auto state = bitsery::quickDeserialization(
      ms, bitsery::InputStreamAdapter{file}, loadedMapFile);

  if (state.first != bitsery::ReaderError::NoError || !state.second) {
    file.clear();
    file.seekg(0, std::ios::beg);
    LegacyMapFile legacyMapFile{};
    auto legacyState = bitsery::quickDeserialization(
        ms, bitsery::InputStreamAdapter{file}, legacyMapFile);
    if (legacyState.first != bitsery::ReaderError::NoError ||
        !legacyState.second)
      return false;
    assignLegacyMapFile(std::move(legacyMapFile), loadedMapFile);
  }
  if (!validateBinaryMapFile(loadedMapFile))
    return false;

  deduplicateMemoryRegions(loadedMapFile);
  MapFileData = std::move(loadedMapFile);
  RelationshipIndexesBuilt = false;
  rebuildOutputSectionPointers();
  return true;
}

const std::vector<const DMFX::MapData::OutputSection *> &
DMFX::MapData::getOutputSectionVector() const {
  ensureBinaryMapLoaded();
  return OutputSectionPtrs;
}

const std::vector<DMFX::MapData::Segment> &
DMFX::MapData::getSegmentVector() const {
  ensureBinaryMapLoaded();
  return MapFileData.segments;
}

const std::vector<DMFX::MapData::Padding> &
DMFX::MapData::getOutputSectionPaddingVector() const {
  ensureBinaryMapLoaded();
  return MapFileData.outputSectionPaddings;
}

const std::vector<DMFX::MapData::InputTable> &
DMFX::MapData::getInputTableVector() const {
  ensureBinaryMapLoaded();
  return MapFileData.inputTableRecords;
}

const std::vector<DMFX::MapData::InputSection> &
DMFX::MapData::getInputSectionVector() const {
  ensureBinaryMapLoaded();
  return MapFileData.inputSections;
}

const std::vector<DMFX::MapData::Rule> &DMFX::MapData::getRuleVector() const {
  ensureBinaryMapLoaded();
  return MapFileData.rules;
}

bool DMFX::MapData::isDiscardedInputSection(const InputSection &section) {
  // The map encodes retained = 0, garbage-collected = 1, and discarded = 2.
  return section.discarded_kind != 0;
}

bool DMFX::MapData::isDiscardedSymbol(uint64_t symbolID) const {
  const auto *symbol = getSymbolFromID(symbolID);
  if (!symbol)
    return false;
  // Common-symbol GC metadata can mark a symbol independently of its section.
  if (DiscardedCommonSymbolIDs.count(symbolID))
    return true;
  const auto *section = getInputSectionFromID(symbol->input_section_id);
  // Do not discard absolute or sectionless symbols without an explicit GC flag.
  return section && isDiscardedInputSection(*section);
}

const DMFX::MapData::Rule *
DMFX::MapData::getRuleFromID(MapDataTypes::RuleIDType id) const {
  ensureBinaryMapLoaded();
  return getAtOrNull(MapFileData.rules, id);
}

void DMFX::MapData::rebuildRelationshipIndexes() const {
  ensureBinaryMapLoaded();
  if (RelationshipIndexesBuilt)
    return;
  // Publish only complete indexes; source IDs remain in original record order.
  // Filter indexes, not raw vectors, so GUI/dashboard drilldowns and rule
  // counts exclude discarded records without invalidating cross-record
  // references.
  std::unordered_map<uint64_t, std::vector<uint64_t>> inputSectionsByRule;
  std::unordered_map<uint64_t, std::vector<uint64_t>> symbolsByInputSection;
  for (size_t index = 0; index < MapFileData.inputSections.size(); ++index) {
    const auto &section = MapFileData.inputSections[index];
    if (!isDiscardedInputSection(section))
      inputSectionsByRule[section.linker_script_rule_id].push_back(index);
  }
  for (size_t index = 0; index < MapFileData.resolvedSymbols.size(); ++index) {
    if (!isDiscardedSymbol(index))
      symbolsByInputSection[MapFileData.resolvedSymbols[index].input_section_id]
          .push_back(index);
  }
  InputSectionsByRule.swap(inputSectionsByRule);
  SymbolsByInputSection.swap(symbolsByInputSection);
  RelationshipIndexesBuilt = true;
}

const std::vector<uint64_t> &
DMFX::MapData::getInputSectionIDsForRule(uint64_t id) const {
  rebuildRelationshipIndexes();
  static const std::vector<uint64_t> empty;
  const auto found = InputSectionsByRule.find(id);
  return found == InputSectionsByRule.end() ? empty : found->second;
}

const std::vector<uint64_t> &
DMFX::MapData::getSymbolIDsForInputSection(uint64_t id) const {
  rebuildRelationshipIndexes();
  static const std::vector<uint64_t> empty;
  const auto found = SymbolsByInputSection.find(id);
  return found == SymbolsByInputSection.end() ? empty : found->second;
}

const std::vector<DMFX::MapData::Fragment> &
DMFX::MapData::getFragmentVector() const {
  ensureBinaryMapLoaded();
  return MapFileData.fragments;
}

const std::vector<DMFX::MapData::Symbol> &
DMFX::MapData::getResolvedSymbolVector() const {
  ensureBinaryMapLoaded();
  return MapFileData.resolvedSymbols;
}

const std::vector<DMFX::MapData::CommonSymbol> &
DMFX::MapData::getCommonSymbolVector() const {
  ensureBinaryMapLoaded();
  return MapFileData.commonSymbols;
}

const std::vector<DMFX::MapData::LinkerScriptFile> &
DMFX::MapData::getLinkerScriptFileVector() const {
  ensureBinaryMapLoaded();
  return MapFileData.linkerScriptFiles;
}

const std::vector<DMFX::MapData::MemoryRegion> &
DMFX::MapData::getMemoryRegionVector() const {
  ensureBinaryMapLoaded();
  return MapFileData.memoryRegions;
}

const std::vector<const DMFX::MapData::OutputSection *> &
DMFX::MapData::getInputAnalysisOutputSectionVector() const {
  ensureBinaryMapLoaded();
  rebuildInputAnalysisData();
  return InputAnalysisOutputSectionPtrs;
}

const std::vector<DMFX::MapData::InputSection> &
DMFX::MapData::getInputAnalysisInputSectionVector() const {
  ensureBinaryMapLoaded();
  rebuildInputAnalysisData();
  return InputAnalysisInputSections;
}

const std::vector<DMFX::MapData::Symbol> &
DMFX::MapData::getInputAnalysisResolvedSymbolVector() const {
  ensureBinaryMapLoaded();
  rebuildInputAnalysisData();
  return InputAnalysisResolvedSymbols;
}

std::vector<MapDataTypes::InputTableIDType>
DMFX::MapData::getInputAnalysisInputIDsForInput(
    MapDataTypes::InputTableIDType inputID) const {
  return getInputAnalysisInputIDsForInputs({inputID});
}

std::vector<MapDataTypes::InputTableIDType>
DMFX::MapData::getInputAnalysisInputIDsForInputs(
    const std::vector<MapDataTypes::InputTableIDType> &inputIDs) const {
  ensureBinaryMapLoaded();
  std::vector<MapDataTypes::InputTableIDType> selectedIDs;
  std::unordered_set<MapDataTypes::InputTableIDType> seenIDs;

  auto addInputID = [&](MapDataTypes::InputTableIDType id) {
    if (getInputFileFromID(id) && seenIDs.insert(id).second)
      selectedIDs.push_back(id);
  };

  for (auto inputID : inputIDs) {
    const auto *input = getInputFileFromID(inputID);
    if (!input)
      continue;
    addInputID(inputID);
  }

  return selectedIDs;
}

std::vector<DMFX::MapData::InputSection>
DMFX::MapData::getInputAnalysisInputSectionsForInput(
    MapDataTypes::InputTableIDType inputID) const {
  return getInputAnalysisInputSectionsForInputs({inputID});
}

std::vector<DMFX::MapData::InputSection>
DMFX::MapData::getInputAnalysisInputSectionsForInputs(
    const std::vector<MapDataTypes::InputTableIDType> &inputIDs) const {
  const auto selectedIDs = getInputAnalysisInputIDsForInputs(inputIDs);
  std::unordered_set<MapDataTypes::InputTableIDType> selectedIDSet(
      selectedIDs.begin(), selectedIDs.end());
  std::vector<InputSection> inputSections;

  for (const auto &inputSection : getInputAnalysisInputSectionVector()) {
    if (selectedIDSet.count(inputSection.input_file_id))
      inputSections.push_back(inputSection);
  }

  return inputSections;
}

std::vector<DMFX::MapData::Symbol>
DMFX::MapData::getInputAnalysisResolvedSymbolsForInput(
    MapDataTypes::InputTableIDType inputID) const {
  return getInputAnalysisResolvedSymbolsForInputs({inputID});
}

std::vector<DMFX::MapData::Symbol>
DMFX::MapData::getInputAnalysisResolvedSymbolsForInputs(
    const std::vector<MapDataTypes::InputTableIDType> &inputIDs) const {
  const auto selectedIDs = getInputAnalysisInputIDsForInputs(inputIDs);
  std::unordered_set<MapDataTypes::InputTableIDType> selectedIDSet(
      selectedIDs.begin(), selectedIDs.end());
  std::vector<Symbol> symbols;

  for (const auto &symbol : getInputAnalysisResolvedSymbolVector()) {
    if (selectedIDSet.count(symbol.input_file_id))
      symbols.push_back(symbol);
  }

  return symbols;
}

std::vector<const DMFX::MapData::OutputSection *>
DMFX::MapData::getInputAnalysisOutputSectionsForInput(
    MapDataTypes::InputTableIDType inputID) const {
  return getInputAnalysisOutputSectionsForInputs({inputID});
}

std::vector<const DMFX::MapData::OutputSection *>
DMFX::MapData::getInputAnalysisOutputSectionsForInputs(
    const std::vector<MapDataTypes::InputTableIDType> &inputIDs) const {
  std::unordered_set<MapDataTypes::OutputSectionIDType> outputSectionIDs;
  for (const auto &inputSection :
       getInputAnalysisInputSectionsForInputs(inputIDs))
    outputSectionIDs.insert(inputSection.output_section_id);

  std::vector<const OutputSection *> outputSections;
  for (auto outputSectionID : outputSectionIDs) {
    if (const auto *outputSection = getOutputSectionFromID(outputSectionID)) {
      if (!isDebugOutputSection(*outputSection))
        outputSections.push_back(outputSection);
    }
  }

  return outputSections;
}

const std::vector<DMFX::MapData::OutputSectionELFInfo> &
DMFX::MapData::getELFOutputSectionInfo() const {
  ensureBinaryMapLoaded();
  return ELFOutputSectionInfo;
}

const std::vector<DMFX::MapData::SymbolELFInfo> &
DMFX::MapData::getELFSymbolInfo() const {
  ensureBinaryMapLoaded();
  return ELFSymbolInfo;
}

const std::vector<DMFX::MapData::ProgramHeaderELFInfo> &
DMFX::MapData::getELFProgramHeaderInfo() const {
  ensureBinaryMapLoaded();
  return ELFProgramHeaderInfo;
}

std::vector<const DMFX::MapData::SymbolELFInfo *>
DMFX::MapData::getELFSymbols(const ELFSymbolFilter &filter) const {
  ensureBinaryMapLoaded();

  std::vector<const SymbolELFInfo *> filteredSymbols;
  filteredSymbols.reserve(ELFSymbolInfo.size());

  for (const auto &symbol : ELFSymbolInfo) {
    if (filter.match_section_index &&
        symbol.section_index != filter.section_index)
      continue;

    if (filter.match_section_name && symbol.section_name != filter.section_name)
      continue;

    if (filter.match_binding && symbol.binding != filter.binding)
      continue;

    if (filter.match_type && symbol.type != filter.type)
      continue;

    filteredSymbols.push_back(&symbol);
  }

  return filteredSymbols;
}

std::vector<const DMFX::MapData::SymbolELFInfo *>
DMFX::MapData::getELFSymbolsForSectionIndex(uint64_t sectionIndex) const {
  ELFSymbolFilter filter{};
  filter.match_section_index = true;
  filter.section_index = sectionIndex;
  return getELFSymbols(filter);
}

std::vector<const DMFX::MapData::SymbolELFInfo *>
DMFX::MapData::getELFSymbolsForSectionName(
    const std::string &sectionName) const {
  ELFSymbolFilter filter{};
  filter.match_section_name = true;
  filter.section_name = sectionName;
  return getELFSymbols(filter);
}

std::vector<const DMFX::MapData::SymbolELFInfo *>
DMFX::MapData::getELFSymbolsForOutputSectionName(
    const std::string &outputSectionName) const {
  ensureBinaryMapLoaded();

  std::vector<const SymbolELFInfo *> symbols;
  for (const auto &section : ELFOutputSectionInfo) {
    if (section.name != outputSectionName)
      continue;
    auto sectionSymbols = getELFSymbolsForSectionIndex(section.index);
    symbols.insert(symbols.end(), sectionSymbols.begin(), sectionSymbols.end());
  }
  return symbols;
}

std::vector<const DMFX::MapData::SymbolELFInfo *>
DMFX::MapData::getELFSymbolsForBinding(uint32_t binding) const {
  ELFSymbolFilter filter{};
  filter.match_binding = true;
  filter.binding = binding;
  return getELFSymbols(filter);
}

std::vector<const DMFX::MapData::SymbolELFInfo *>
DMFX::MapData::getELFSymbolsForType(uint32_t type) const {
  ELFSymbolFilter filter{};
  filter.match_type = true;
  filter.type = type;
  return getELFSymbols(filter);
}

std::string DMFX::MapData::getStringFromId(uint32_t id) const {
  ensureBinaryMapLoaded();
  if (const auto *stringValue = getAtOrNull(MapFileData.strings, id))
    return *stringValue;
  return {};
}

const DMFX::MapData::OutputSection *DMFX::MapData::getOutputSectionFromID(
    MapDataTypes::OutputSectionIDType id) const {
  ensureBinaryMapLoaded();
  return getAtOrNull(MapFileData.outputSections, id);
}

std::string
DMFX::MapData::getOutputSectionName(const OutputSection &section) const {
  return getStringFromId(section.output_section_name_id);
}

std::string DMFX::MapData::getOutputSectionNameFromID(
    MapDataTypes::OutputSectionIDType id) const {
  if (const auto *section = getOutputSectionFromID(id))
    return getOutputSectionName(*section);
  return {};
}

const DMFX::MapData::InputSection *DMFX::MapData::getInputSectionFromID(
    MapDataTypes::InputSectionIDType id) const {
  ensureBinaryMapLoaded();
  return getAtOrNull(MapFileData.inputSections, id);
}

std::string
DMFX::MapData::getInputSectionName(const InputSection &section) const {
  return getStringFromId(static_cast<uint32_t>(section.input_section_id));
}

std::string DMFX::MapData::getInputSectionNameFromID(
    MapDataTypes::InputSectionIDType id) const {
  if (const auto *section = getInputSectionFromID(id))
    return getInputSectionName(*section);
  return {};
}

const DMFX::MapData::InputTable *
DMFX::MapData::getInputFileFromID(MapDataTypes::InputTableIDType id) const {
  ensureBinaryMapLoaded();
  return getAtOrNull(MapFileData.inputTableRecords, id);
}

std::string DMFX::MapData::getInputFileName(const InputTable &inputFile) const {
  return getStringFromId(inputFile.member_or_object_file_id);
}

std::string DMFX::MapData::getArchiveName(const InputTable &inputFile) const {
  if (inputFile.archive_file_entry_id == 0)
    return {};

  // archive_file_entry_id is a string-table id in the bitsery schema.
  return getStringFromId(inputFile.archive_file_entry_id);
}

std::string
DMFX::MapData::getInputFileNameFromID(MapDataTypes::InputTableIDType id) const {
  if (const auto *inputFile = getInputFileFromID(id))
    return getInputFileName(*inputFile);
  return {};
}

std::string DMFX::MapData::getArchiveNameFromInputFileID(
    MapDataTypes::InputTableIDType id) const {
  if (const auto *inputFile = getInputFileFromID(id))
    return getArchiveName(*inputFile);
  return {};
}

std::string DMFX::MapData::getSymbolTypeString(const Symbol &symbol) const {
  if (symbol.is_common)
    return "COMMON";
  if (symbol.is_function_type)
    return "FUNC";
  if (symbol.is_object_type)
    return "OBJECT";
  if (symbol.is_section_type)
    return "SECTION";
  if (symbol.is_file_type)
    return "FILE";
  if (symbol.is_no_type)
    return "NOTYPE";
  return "UNKNOWN";
}

std::string DMFX::MapData::getSymbolBindingString(const Symbol &symbol) const {
  switch (symbol.symbol_binding) {
  case 0:
    return "Global";
  case 1:
    return "Weak";
  case 2:
    return "Local";
  default:
    return "Unknown";
  }
}

const DMFX::MapData::Padding *
DMFX::MapData::getPaddingFromID(MapDataTypes::PaddingIDType id) const {
  ensureBinaryMapLoaded();
  return getAtOrNull(MapFileData.outputSectionPaddings, id);
}

const DMFX::MapData::Segment *
DMFX::MapData::getSegmentFromID(MapDataTypes::SegmentIDType id) const {
  ensureBinaryMapLoaded();
  return getAtOrNull(MapFileData.segments, id);
}

std::string DMFX::MapData::getSegmentName(const Segment &segment) const {
  return getStringFromId(segment.segment_name_id);
}

std::string
DMFX::MapData::getSegmentNameFromID(MapDataTypes::SegmentIDType id) const {
  if (const auto *segment = getSegmentFromID(id))
    return getSegmentName(*segment);
  return {};
}

const DMFX::MapData::Symbol *
DMFX::MapData::getSymbolFromID(MapDataTypes::ResolvedSymbolIDType id) const {
  ensureBinaryMapLoaded();
  return getAtOrNull(MapFileData.resolvedSymbols, id);
}

std::string DMFX::MapData::getSymbolName(const Symbol &symbol) const {
  return getStringFromId(symbol.symbol_name_id);
}

std::string DMFX::MapData::getSymbolNameFromID(
    MapDataTypes::ResolvedSymbolIDType id) const {
  if (const auto *symbol = getSymbolFromID(id))
    return getSymbolName(*symbol);
  return {};
}

const DMFX::MapData::CommonSymbol *DMFX::MapData::getCommonSymbolFromID(
    MapDataTypes::CommonSymbolIDType id) const {
  ensureBinaryMapLoaded();
  return getAtOrNull(MapFileData.commonSymbols, id);
}

#define INTTOELFTSTR(enum)                                                     \
  case enum:                                                                   \
    return #enum;
std::string DMFX::MapData::getELFTypeString(uint32_t type) const {
  if (type == SHT_HEXAGON_ATTRIBUTES) {
    if (hasArchitectureName(MapFileData.header.architecture_name, "hexagon"))
      return "SHT_HEXAGON_ATTRIBUTES";
    if (hasArchitectureName(MapFileData.header.architecture_name, "riscv"))
      return "SHT_RISCV_ATTRIBUTES";
  }

  const auto metadataType = MapFileData.elfTypes.elf_section_types.find(type);
  if (metadataType != MapFileData.elfTypes.elf_section_types.end())
    return metadataType->second;

  switch (type) {
    INTTOELFTSTR(SHT_NULL);
    INTTOELFTSTR(SHT_PROGBITS);
    INTTOELFTSTR(SHT_SYMTAB);
    INTTOELFTSTR(SHT_STRTAB);
    INTTOELFTSTR(SHT_RELA);
    INTTOELFTSTR(SHT_HASH);
    INTTOELFTSTR(SHT_DYNAMIC);
    INTTOELFTSTR(SHT_NOTE);
    INTTOELFTSTR(SHT_NOBITS);
    INTTOELFTSTR(SHT_REL);
    INTTOELFTSTR(SHT_SHLIB);
    INTTOELFTSTR(SHT_DYNSYM);
  default:
    break;
  }
  return "Not Defined";
}

std::string DMFX::MapData::getFlagString(uint32_t flag) const {
  std::vector<std::string> flags;
  if (flag & SHF_WRITE)
    flags.push_back("W");
  if (flag & SHF_ALLOC)
    flags.push_back("A");
  if (flag & SHF_EXECINSTR)
    flags.push_back("X");
  if ((flag & SHF_HEX_GPREL) &&
      hasArchitectureName(MapFileData.header.architecture_name, "hexagon"))
    flags.push_back("GPREL");
  if (flag &
      (SHF_MASKPROC &
       ~(hasArchitectureName(MapFileData.header.architecture_name, "hexagon")
             ? SHF_HEX_GPREL
             : 0)))
    flags.push_back("p");

  // prepare string from vector of flag strings.
  std::string flagStr;
  for (auto f : flags)
    flagStr += f + " ";
  return flagStr;
}

std::string DMFX::MapData::getELFSegmentTypeString(uint32_t type) const {
  if (type == PT_RISCV_ATTRIBUTES) {
    if (hasArchitectureName(MapFileData.header.architecture_name, "hexagon"))
      return "PT_HEXAGON_ATTRIBUTES";
    if (hasArchitectureName(MapFileData.header.architecture_name, "riscv"))
      return "PT_RISCV_ATTRIBUTES";
  }

  switch (type) {
  case PT_NULL:
    return "PT_NULL";
  case PT_LOAD:
    return "PT_LOAD";
  case PT_DYNAMIC:
    return "PT_DYNAMIC";
  case PT_INTERP:
    return "PT_INTERP";
  case PT_NOTE:
    return "PT_NOTE";
  case PT_SHLIB:
    return "PT_SHLIB";
  case PT_PHDR:
    return "PT_PHDR";
  case PT_TLS:
    return "PT_TLS";
  case PT_GNU_EH_FRAME:
    return "PT_GNU_EH_FRAME";
  case PT_GNU_STACK:
    return "PT_GNU_STACK";
  case PT_GNU_RELRO:
    return "PT_GNU_RELRO";
  case PT_SUNWBSS:
    return "PT_SUNWBSS";
  case PT_SUNWSTACK:
    return "PT_SUNWSTACK";
  default:
    break;
  }
  return "UNKNOWN";
}

std::string DMFX::MapData::getElfSegmentFlagString(uint32_t flag) const {
  std::vector<std::string> flags;
  if (flag & PF_R)
    flags.push_back("R");
  if (flag & PF_W)
    flags.push_back("W");
  if (flag & PF_X)
    flags.push_back("X");
  if (flag & PF_MASKOS)
    flags.push_back("OS");
  if (flag & PF_MASKPROC)
    flags.push_back("PROC");
  return joinFlagNames(flags);
}

DMFX::MapData::SectionType
DMFX::MapData::getSectionType(const OutputSection &section) const {
  return classifySectionType(section.output_section_permissions,
                             section.output_section_type,
                             getStringFromId(section.output_section_name_id));
}

DMFX::MapData::SectionType
DMFX::MapData::getSectionType(const InputSection &section) const {
  return classifySectionType(section.elf_section_flag, section.elf_section_type,
                             getInputSectionName(section));
}

DMFX::MapData::SectionType
DMFX::MapData::getSectionType(const OutputSectionELFInfo &section) const {
  return classifySectionType(
      saturateToUInt32(section.output_section_permissions),
      section.output_section_type, section.name);
}

std::string DMFX::MapData::getSectionTypeString(SectionType type) const {
  switch (type) {
  case Code:
    return "Code";
  case Data:
    return "Data";
  case ReadOnly:
    return "Read Only";
  case Debug:
    return "Debug";
  case BSS:
    return "BSS";
  case NoAlloc:
    return "No Alloc";
  default:
    return "Ignore";
  }
}

DMFX::MapData::OutputSectionSizeTotals
DMFX::MapData::getOutputSectionSizeTotalsByType() const {
  ensureBinaryMapLoaded();

  OutputSectionSizeTotals totals{{Code, 0},   {Data, 0}, {ReadOnly, 0},
                                 {Debug, 0},  {BSS, 0},  {Ignore, 0},
                                 {NoAlloc, 0}};

  if (MapFileData.outputSections.empty()) {
    // Input-only maps must not count discarded sections in summary totals.
    for (const auto &section : MapFileData.inputSections)
      if (!isDiscardedInputSection(section))
        totals[getSectionType(section)] += section.section_size;
  } else {
    for (const auto &section : MapFileData.outputSections)
      totals[getSectionType(section)] += section.output_section_size;
  }

  return totals;
}

bool DMFX::MapData::hasOutputSections() const {
  ensureBinaryMapLoaded();
  return !MapFileData.outputSections.empty();
}

std::string
DMFX::MapData::getBuildString(const std::string &mapFileName) const {
  auto lastSlash = mapFileName.find_last_of("/\\");
  if (lastSlash == std::string::npos)
    return mapFileName;
  return mapFileName.substr(lastSlash + 1);
}

std::vector<DMFX::MapData::OutputSectionSymbolDiff>
DMFX::MapData::buildOutputSectionSymbolDiff(const DMFX::MapData *oldMapData,
                                            const DMFX::MapData *newMapData) {
  const bool oldLoaded = oldMapData && oldMapData->ensureBinaryMapLoaded();
  const bool newLoaded = newMapData && newMapData->ensureBinaryMapLoaded();
  const DMFX::MapData *effectiveOldMapData = oldLoaded ? oldMapData : nullptr;
  const DMFX::MapData *effectiveNewMapData = newLoaded ? newMapData : nullptr;

  struct SymbolDescriptor {
    std::string key;
    std::string symbolName;
    std::string archiveName;
    std::string objectName;
    std::string symbolType;
    std::string outputSectionName;
    uint64_t symbolValue = 0;
    uint64_t symbolSize = 0;
  };

  std::map<std::string, OutputSectionSymbolDiff> sectionDiffs;

  auto getSectionEntry =
      [&sectionDiffs](
          const std::string &sectionName) -> OutputSectionSymbolDiff & {
    const std::string normalizedSectionName =
        sectionName.empty() ? "<unknown>" : sectionName;
    auto [entryIterator, inserted] =
        sectionDiffs.try_emplace(normalizedSectionName);
    if (inserted)
      entryIterator->second.section_name = normalizedSectionName;
    return entryIterator->second;
  };

  auto getSymbolTypeString = [](const Symbol &symbol) {
    if (symbol.is_common)
      return std::string("COMMON");
    if (symbol.is_function_type)
      return std::string("FUNC");
    if (symbol.is_object_type)
      return std::string("OBJECT");
    if (symbol.is_section_type)
      return std::string("SECTION");
    if (symbol.is_file_type)
      return std::string("FILE");
    if (symbol.is_no_type)
      return std::string("NOTYPE");
    return std::string("UNKNOWN");
  };

  auto getOutputSectionNameFromSymbol = [](const DMFX::MapData *mapData,
                                           const Symbol &symbol) {
    if (!mapData)
      return std::string();

    const auto inputSectionIndex = static_cast<size_t>(symbol.input_section_id);
    if (inputSectionIndex >= mapData->MapFileData.inputSections.size())
      return std::string();
    const auto &inputSection =
        mapData->MapFileData.inputSections[inputSectionIndex];

    const auto outputSectionIndex =
        static_cast<size_t>(inputSection.output_section_id);
    if (outputSectionIndex >= mapData->MapFileData.outputSections.size())
      return std::string();
    const auto &outputSection =
        mapData->MapFileData.outputSections[outputSectionIndex];

    return mapData->getStringFromId(outputSection.output_section_name_id);
  };

  auto getInputFileNames = [](const DMFX::MapData *mapData,
                              const Symbol &symbol) {
    std::pair<std::string, std::string> names;
    if (!mapData)
      return names;

    const auto inputFileIndex = static_cast<size_t>(symbol.input_file_id);
    if (inputFileIndex >= mapData->MapFileData.inputTableRecords.size())
      return names;

    const auto &inputFile =
        mapData->MapFileData.inputTableRecords[inputFileIndex];
    names.first = mapData->getStringFromId(inputFile.archive_file_entry_id);
    names.second = mapData->getStringFromId(inputFile.member_or_object_file_id);
    return names;
  };

  auto collectSectionData = [&](const DMFX::MapData *mapData, bool oldBuild) {
    if (!mapData)
      return;

    for (const auto &outputSection : mapData->MapFileData.outputSections) {
      auto &sectionEntry = getSectionEntry(
          mapData->getStringFromId(outputSection.output_section_name_id));
      if (oldBuild) {
        sectionEntry.has_old_section = true;
        sectionEntry.old_section_size += outputSection.output_section_size;
      } else {
        sectionEntry.has_new_section = true;
        sectionEntry.new_section_size += outputSection.output_section_size;
      }
    }
  };

  auto collectSymbols = [&](const DMFX::MapData *mapData) {
    std::vector<SymbolDescriptor> symbols;
    if (!mapData)
      return symbols;

    symbols.reserve(mapData->MapFileData.resolvedSymbols.size());
    // Apply the same retention checks as Symbols so diff drilldowns agree.
    for (size_t index = 0; index < mapData->MapFileData.resolvedSymbols.size();
         ++index) {
      if (mapData->isDiscardedSymbol(index))
        continue;
      const auto &symbol = mapData->MapFileData.resolvedSymbols[index];
      SymbolDescriptor descriptor;
      descriptor.symbolName = mapData->getSymbolName(symbol);
      const auto inputFileNames = getInputFileNames(mapData, symbol);
      descriptor.archiveName = inputFileNames.first;
      descriptor.objectName = inputFileNames.second;
      descriptor.symbolType = getSymbolTypeString(symbol);
      descriptor.outputSectionName =
          getOutputSectionNameFromSymbol(mapData, symbol);
      descriptor.symbolValue = symbol.symbol_value;
      descriptor.symbolSize = symbol.symbol_size;

      descriptor.key = descriptor.symbolName + "\n" + descriptor.archiveName +
                       "\n" + descriptor.objectName + "\n" +
                       descriptor.symbolType;
      symbols.push_back(std::move(descriptor));
    }

    return symbols;
  };

  collectSectionData(effectiveOldMapData, true);
  collectSectionData(effectiveNewMapData, false);

  const auto oldSymbols = collectSymbols(effectiveOldMapData);
  const auto newSymbols = collectSymbols(effectiveNewMapData);

  std::unordered_map<std::string, std::vector<size_t>> newSymbolIndicesByKey;
  newSymbolIndicesByKey.reserve(newSymbols.size());
  for (size_t index = 0; index < newSymbols.size(); ++index)
    newSymbolIndicesByKey[newSymbols[index].key].push_back(index);

  std::vector<bool> newMatched(newSymbols.size(), false);

  auto findMatchingNewSymbolIndex =
      [&newMatched, &newSymbols](const std::vector<size_t> &candidateIndices,
                                 const SymbolDescriptor &oldSymbol) {
        size_t bestIndex = std::numeric_limits<size_t>::max();
        std::tuple<int, uint64_t, uint64_t> bestScore{};
        bool found = false;

        for (const size_t candidateIndex : candidateIndices) {
          if (candidateIndex >= newMatched.size() || newMatched[candidateIndex])
            continue;

          const auto &newSymbol = newSymbols[candidateIndex];
          int exactMatches = 0;
          if (oldSymbol.symbolValue == newSymbol.symbolValue)
            ++exactMatches;
          if (oldSymbol.symbolSize == newSymbol.symbolSize)
            ++exactMatches;
          if (oldSymbol.outputSectionName == newSymbol.outputSectionName)
            ++exactMatches;

          const uint64_t valueDelta =
              oldSymbol.symbolValue >= newSymbol.symbolValue
                  ? oldSymbol.symbolValue - newSymbol.symbolValue
                  : newSymbol.symbolValue - oldSymbol.symbolValue;
          const uint64_t sizeDelta =
              oldSymbol.symbolSize >= newSymbol.symbolSize
                  ? oldSymbol.symbolSize - newSymbol.symbolSize
                  : newSymbol.symbolSize - oldSymbol.symbolSize;
          const auto score =
              std::make_tuple(-exactMatches, valueDelta + sizeDelta,
                              static_cast<uint64_t>(candidateIndex));

          if (!found || score < bestScore) {
            found = true;
            bestScore = score;
            bestIndex = candidateIndex;
          }
        }

        return bestIndex;
      };

  for (const auto &oldSymbol : oldSymbols) {
    auto candidatesIterator = newSymbolIndicesByKey.find(oldSymbol.key);
    if (candidatesIterator == newSymbolIndicesByKey.end()) {
      OutputSectionSymbolDiffSymbol removedSymbol;
      removedSymbol.kind = SymbolDiffKind::Removed;
      removedSymbol.symbol_name = oldSymbol.symbolName;
      removedSymbol.archive_name = oldSymbol.archiveName;
      removedSymbol.object_name = oldSymbol.objectName;
      removedSymbol.symbol_type = oldSymbol.symbolType;
      removedSymbol.has_old_symbol = true;
      removedSymbol.old_symbol_value = oldSymbol.symbolValue;
      removedSymbol.old_symbol_size = oldSymbol.symbolSize;
      removedSymbol.old_output_section_name = oldSymbol.outputSectionName;
      getSectionEntry(oldSymbol.outputSectionName)
          .removed_symbols.push_back(std::move(removedSymbol));
      continue;
    }

    const size_t matchedNewIndex =
        findMatchingNewSymbolIndex(candidatesIterator->second, oldSymbol);
    if (matchedNewIndex == std::numeric_limits<size_t>::max()) {
      OutputSectionSymbolDiffSymbol removedSymbol;
      removedSymbol.kind = SymbolDiffKind::Removed;
      removedSymbol.symbol_name = oldSymbol.symbolName;
      removedSymbol.archive_name = oldSymbol.archiveName;
      removedSymbol.object_name = oldSymbol.objectName;
      removedSymbol.symbol_type = oldSymbol.symbolType;
      removedSymbol.has_old_symbol = true;
      removedSymbol.old_symbol_value = oldSymbol.symbolValue;
      removedSymbol.old_symbol_size = oldSymbol.symbolSize;
      removedSymbol.old_output_section_name = oldSymbol.outputSectionName;
      getSectionEntry(oldSymbol.outputSectionName)
          .removed_symbols.push_back(std::move(removedSymbol));
      continue;
    }

    newMatched[matchedNewIndex] = true;
    const auto &newSymbol = newSymbols[matchedNewIndex];
    const bool isModified =
        oldSymbol.symbolValue != newSymbol.symbolValue ||
        oldSymbol.symbolSize != newSymbol.symbolSize ||
        oldSymbol.outputSectionName != newSymbol.outputSectionName;
    if (!isModified)
      continue;

    OutputSectionSymbolDiffSymbol modifiedSymbol;
    modifiedSymbol.kind = SymbolDiffKind::Modified;
    modifiedSymbol.symbol_name = oldSymbol.symbolName;
    modifiedSymbol.archive_name = oldSymbol.archiveName;
    modifiedSymbol.object_name = oldSymbol.objectName;
    modifiedSymbol.symbol_type = oldSymbol.symbolType;
    modifiedSymbol.has_old_symbol = true;
    modifiedSymbol.has_new_symbol = true;
    modifiedSymbol.old_symbol_value = oldSymbol.symbolValue;
    modifiedSymbol.new_symbol_value = newSymbol.symbolValue;
    modifiedSymbol.old_symbol_size = oldSymbol.symbolSize;
    modifiedSymbol.new_symbol_size = newSymbol.symbolSize;
    modifiedSymbol.old_output_section_name = oldSymbol.outputSectionName;
    modifiedSymbol.new_output_section_name = newSymbol.outputSectionName;

    getSectionEntry(oldSymbol.outputSectionName)
        .modified_symbols.push_back(modifiedSymbol);
    if (oldSymbol.outputSectionName != newSymbol.outputSectionName)
      getSectionEntry(newSymbol.outputSectionName)
          .modified_symbols.push_back(std::move(modifiedSymbol));
  }

  for (size_t index = 0; index < newSymbols.size(); ++index) {
    if (newMatched[index])
      continue;

    const auto &newSymbol = newSymbols[index];
    OutputSectionSymbolDiffSymbol addedSymbol;
    addedSymbol.kind = SymbolDiffKind::Added;
    addedSymbol.symbol_name = newSymbol.symbolName;
    addedSymbol.archive_name = newSymbol.archiveName;
    addedSymbol.object_name = newSymbol.objectName;
    addedSymbol.symbol_type = newSymbol.symbolType;
    addedSymbol.has_new_symbol = true;
    addedSymbol.new_symbol_value = newSymbol.symbolValue;
    addedSymbol.new_symbol_size = newSymbol.symbolSize;
    addedSymbol.new_output_section_name = newSymbol.outputSectionName;
    getSectionEntry(newSymbol.outputSectionName)
        .added_symbols.push_back(std::move(addedSymbol));
  }

  auto symbolDiffSort = [](const OutputSectionSymbolDiffSymbol &lhs,
                           const OutputSectionSymbolDiffSymbol &rhs) {
    return std::tie(lhs.symbol_name, lhs.archive_name, lhs.object_name,
                    lhs.old_symbol_size, lhs.new_symbol_size,
                    lhs.old_symbol_value, lhs.new_symbol_value) <
           std::tie(rhs.symbol_name, rhs.archive_name, rhs.object_name,
                    rhs.old_symbol_size, rhs.new_symbol_size,
                    rhs.old_symbol_value, rhs.new_symbol_value);
  };

  std::vector<OutputSectionSymbolDiff> result;
  result.reserve(sectionDiffs.size());
  for (auto &[name, sectionDiff] : sectionDiffs) {
    std::sort(sectionDiff.added_symbols.begin(),
              sectionDiff.added_symbols.end(), symbolDiffSort);
    std::sort(sectionDiff.removed_symbols.begin(),
              sectionDiff.removed_symbols.end(), symbolDiffSort);
    std::sort(sectionDiff.modified_symbols.begin(),
              sectionDiff.modified_symbols.end(), symbolDiffSort);
    result.push_back(std::move(sectionDiff));
  }

  return result;
}

void DMFX::MapData::populateMissingOutputSectionFieldsFromELF() const {
  if (MapFileData.outputSections.empty() || ELFOutputSectionInfo.empty())
    return;

  const auto sectionLookups = buildELFSectionLookups(ELFOutputSectionInfo);

  for (auto &outputSection : MapFileData.outputSections) {
    const auto *elfSection = findMatchingELFSection(
        outputSection, MapFileData.strings, sectionLookups);

    if (!elfSection)
      continue;

    fillMissingOutputSectionFields(outputSection, *elfSection);
  }
}

void DMFX::MapData::populateSegmentOutputSectionMappingFromELF() const {
  if (MapFileData.segments.empty() || MapFileData.outputSections.empty())
    return;
  if (ELFProgramHeaderInfo.empty() || ELFOutputSectionInfo.empty())
    return;

  std::vector<const ProgramHeaderELFInfo *> segmentProgramHeaders(
      MapFileData.segments.size(), nullptr);
  for (size_t segmentIndex = 0; segmentIndex < MapFileData.segments.size();
       ++segmentIndex)
    segmentProgramHeaders[segmentIndex] = findMatchingProgramHeader(
        MapFileData.segments[segmentIndex], ELFProgramHeaderInfo);

  const auto sectionLookups = buildELFSectionLookups(ELFOutputSectionInfo);

  for (size_t sectionIndex = 1;
       sectionIndex < MapFileData.outputSections.size(); ++sectionIndex) {
    OutputSection &outputSection = MapFileData.outputSections[sectionIndex];
    if (outputSection.output_section_size == 0)
      continue;

    const auto *elfSection = findMatchingELFSection(
        outputSection, MapFileData.strings, sectionLookups);
    if (!elfSection)
      continue;

    const bool sectionIsAlloc =
        (elfSection->output_section_permissions & SHF_ALLOC) != 0;
    const bool sectionIsTLS =
        (elfSection->output_section_permissions & SHF_TLS) != 0;

    std::vector<uint32_t> elfDerivedSegmentIDs;
    for (size_t segmentIndex = 0; segmentIndex < MapFileData.segments.size();
         ++segmentIndex) {
      const auto *programHeader = segmentProgramHeaders[segmentIndex];
      if (!programHeader)
        continue;
      if (!programHeaderContainsOutputSection(
              *programHeader, elfSection->virtual_address,
              elfSection->output_section_offset,
              elfSection->output_section_size, sectionIsAlloc, sectionIsTLS))
        continue;
      elfDerivedSegmentIDs.push_back(static_cast<uint32_t>(segmentIndex));
    }

    if (outputSection.segment_id.empty()) {
      for (uint32_t segmentID : elfDerivedSegmentIDs) {
        outputSection.segment_id.push_back(segmentID);
        auto &segmentOutputSectionIDs =
            MapFileData.segments[segmentID].output_section_id;
        if (std::find(segmentOutputSectionIDs.begin(),
                      segmentOutputSectionIDs.end(),
                      static_cast<uint32_t>(sectionIndex)) ==
            segmentOutputSectionIDs.end())
          segmentOutputSectionIDs.push_back(
              static_cast<uint32_t>(sectionIndex));
      }
      continue;
    }

    std::vector<uint32_t> mapSegmentIDs = outputSection.segment_id;
    std::sort(mapSegmentIDs.begin(), mapSegmentIDs.end());
    std::vector<uint32_t> sortedELFSegmentIDs = elfDerivedSegmentIDs;
    std::sort(sortedELFSegmentIDs.begin(), sortedELFSegmentIDs.end());

    if (mapSegmentIDs != sortedELFSegmentIDs) {
      const auto *sectionName = getAtOrNull(
          MapFileData.strings, outputSection.output_section_name_id);
      std::cerr << "DMFX: output section '"
                << (sectionName ? *sectionName : std::string())
                << "' segment mapping mismatch: map file segments=["
                << formatSegmentIDList(mapSegmentIDs)
                << "], ELF-derived segments=["
                << formatSegmentIDList(sortedELFSegmentIDs) << "]\n";
    }
  }
}

void DMFX::MapData::populateBinaryMapFromELFData() const {
  MapFileData = {};
  if (FileType == ELFFileType::Relocatable) {
    const auto objectPath = std::filesystem::path(ELFInputFileName);
    const auto fileName = objectPath.filename().string();
    const std::string objectName =
        fileName.empty() ? ELFInputFileName : fileName;

    MapFileData.strings.push_back("");
    MapFileData.strings.push_back(objectName);
    InputTable inputTable{};
    inputTable.member_or_object_file_id = 1;
    MapFileData.inputTableRecords.push_back(std::move(inputTable));

    std::unordered_map<uint64_t, uint64_t> inputSectionIDByELFIndex;
    inputSectionIDByELFIndex.reserve(ELFOutputSectionInfo.size());
    MapFileData.inputSections.reserve(ELFOutputSectionInfo.size());
    MapFileData.fragments.reserve(ELFOutputSectionInfo.size());
    for (const auto &section : ELFOutputSectionInfo) {
      const auto sectionNameID =
          static_cast<uint32_t>(MapFileData.strings.size());
      MapFileData.strings.push_back(section.name.empty() ? "<unnamed>"
                                                         : section.name);

      InputSection inputSection{};
      inputSection.input_section_id = sectionNameID;
      inputSection.virtual_address = section.virtual_address;
      inputSection.physical_address = section.virtual_address;
      inputSection.section_offset = section.output_section_offset;
      inputSection.section_size = section.output_section_size;
      inputSection.input_file_id = 0;
      inputSection.elf_section_type = section.output_section_type;
      inputSection.elf_section_flag =
          saturateToUInt32(section.output_section_permissions);
      inputSection.section_alignment =
          saturateToUInt32(section.output_section_alignment);
      inputSection.entry_size = saturateToUInt32(section.entry_size);
      inputSection.output_section_id = std::numeric_limits<uint64_t>::max();
      inputSection.link_index = section.link_index;
      inputSection.section_info = section.section_info;

      const auto inputSectionID = MapFileData.inputSections.size();
      MapFileData.inputSections.push_back(std::move(inputSection));
      inputSectionIDByELFIndex.emplace(section.index, inputSectionID);

      Fragment fragment{};
      fragment.fragment_size = section.output_section_size;
      fragment.fragment_owning_section_id = inputSectionID;
      MapFileData.fragments.push_back(std::move(fragment));
    }

    MapFileData.resolvedSymbols.reserve(ELFSymbolInfo.size());
    for (const auto &elfSymbol : ELFSymbolInfo) {
      const auto inputSectionID =
          inputSectionIDByELFIndex.find(elfSymbol.section_index);
      if (inputSectionID == inputSectionIDByELFIndex.end() ||
          elfSymbol.name.empty())
        continue;

      Symbol symbol{};
      symbol.symbol_name_id = static_cast<uint32_t>(MapFileData.strings.size());
      MapFileData.strings.push_back(elfSymbol.name);
      symbol.symbol_value = elfSymbol.value;
      symbol.input_section_id = inputSectionID->second;
      symbol.symbol_size = elfSymbol.size;
      symbol.input_file_id = 0;
      symbol.symbol_binding = symbolBindingFromELF(elfSymbol.binding);
      setSymbolTypeFlagsFromELFType(symbol, elfSymbol.type);
      MapFileData.resolvedSymbols.push_back(std::move(symbol));
    }

    rebuildOutputSectionPointers();
    return;
  }

  MapFileData.strings.reserve(ELFOutputSectionInfo.size());
  MapFileData.outputSections.reserve(ELFOutputSectionInfo.size());

  for (const auto &section : ELFOutputSectionInfo) {
    const auto sectionNameId =
        static_cast<uint32_t>(MapFileData.strings.size());
    MapFileData.strings.push_back(section.name);
    MapFileData.outputSections.push_back(
        makeOutputSectionFromELFInfo(section, sectionNameId));
  }

  MapFileData.segments.reserve(ELFProgramHeaderInfo.size());
  for (const auto &programHeader : ELFProgramHeaderInfo)
    MapFileData.segments.push_back(makeSegmentFromELFInfo(programHeader));

  rebuildOutputSectionPointers();
}

void DMFX::MapData::rebuildOutputSectionPointers() const {
  // Record reconstruction invalidates relationship indexes as well as
  // pointers; the next drilldown rebuilds indexes from the final records.
  RelationshipIndexesBuilt = false;
  InputSectionsByRule.clear();
  SymbolsByInputSection.clear();
  OutputSectionPtrs.clear();
  // Rebuild the GC lookup with the records, keeping per-symbol checks constant
  // time and avoiding stale common-symbol IDs after a reload or ELF fallback.
  DiscardedCommonSymbolIDs.clear();
  for (const auto &symbol : MapFileData.commonSymbols)
    if (symbol.is_garbage_collected)
      DiscardedCommonSymbolIDs.insert(symbol.resolved_symbol_id);
  OutputSectionPtrs.reserve(MapFileData.outputSections.size());
  for (auto &section : MapFileData.outputSections)
    OutputSectionPtrs.push_back(&section);
  InputAnalysisDataBuilt = false;
}

void DMFX::MapData::rebuildInputAnalysisData() const {
  if (InputAnalysisDataBuilt)
    return;

  InputAnalysisOutputSectionPtrs.clear();
  InputAnalysisInputSections.clear();
  InputAnalysisResolvedSymbols.clear();

  InputAnalysisOutputSectionPtrs.reserve(MapFileData.outputSections.size());
  for (const auto *section : OutputSectionPtrs) {
    if (section && !isDebugOutputSection(*section))
      InputAnalysisOutputSectionPtrs.push_back(section);
  }

  InputAnalysisInputSections.reserve(MapFileData.inputSections.size());
  // Both frontends consume these snapshots for tables, trees, and charts;
  // filter discarded contributions here as well as the existing debug records.
  for (const auto &inputSection : MapFileData.inputSections) {
    if (!isDiscardedInputSection(inputSection) &&
        !isDebugInputSection(inputSection))
      InputAnalysisInputSections.push_back(inputSection);
  }

  InputAnalysisResolvedSymbols.reserve(MapFileData.resolvedSymbols.size());
  for (size_t index = 0; index < MapFileData.resolvedSymbols.size(); ++index) {
    const auto &symbol = MapFileData.resolvedSymbols[index];
    if (!isDiscardedSymbol(index) && !isDebugSymbol(symbol))
      InputAnalysisResolvedSymbols.push_back(symbol);
  }

  InputAnalysisDataBuilt = true;
}

bool DMFX::MapData::isDebugOutputSection(const OutputSection &section) const {
  return getSectionType(section) == Debug;
}

bool DMFX::MapData::isDebugInputSection(const InputSection &section) const {
  const auto *outputSection = getOutputSectionFromID(section.output_section_id);
  if (outputSection && isDebugOutputSection(*outputSection))
    return true;
  return isDebugSectionName(getInputSectionName(section));
}

bool DMFX::MapData::isDebugSymbol(const Symbol &symbol) const {
  const auto *inputSection = getInputSectionFromID(symbol.input_section_id);
  if (inputSection && isDebugInputSection(*inputSection))
    return true;
  return false;
}

void DMFX::MapData::clearBinaryMapData() const {
  // Drop cached IDs with their source records so no stale relationships
  // survive a failed load or a loader fallback to another input format.
  RelationshipIndexesBuilt = false;
  InputSectionsByRule.clear();
  SymbolsByInputSection.clear();
  MapFileData = {};
  OutputSectionPtrs.clear();
  DiscardedCommonSymbolIDs.clear();
  InputAnalysisDataBuilt = false;
  InputAnalysisOutputSectionPtrs.clear();
  InputAnalysisInputSections.clear();
  InputAnalysisResolvedSymbols.clear();
}

void DMFX::MapData::clearELFData() const {
  ELFOutputSectionInfo.clear();
  ELFSymbolInfo.clear();
  ELFProgramHeaderInfo.clear();
  FileType = ELFFileType::Unknown;
  ELFInputFileName.clear();
}

bool DMFX::MapData::populateFromArchive(const std::string &filename) const {
  std::vector<ArchiveMemberInfo> archiveMembers;
  std::vector<ArchiveSectionInfo> archiveSections;
  std::vector<ArchiveSymbolInfo> archiveSymbols;
  std::string errorMessage;
  if (!LLVMArchiveReader::readArchive(filename, archiveMembers, archiveSections,
                                      archiveSymbols, errorMessage)) {
    return false;
  }

  clearELFData();
  MapFileData = {};

  std::unordered_map<std::string, uint32_t> stringIDs;
  stringIDs.reserve(archiveSections.size() + archiveSymbols.size() +
                    archiveMembers.size() + 8);
  auto internString = [&](const std::string &value) {
    const auto found = stringIDs.find(value);
    if (found != stringIDs.end())
      return found->second;
    const auto newID = static_cast<uint32_t>(MapFileData.strings.size());
    MapFileData.strings.push_back(value);
    stringIDs.emplace(value, newID);
    return newID;
  };

  // Bitsery map records treat 0 as "not present" for many optional string ids.
  // Reserve id 0 as empty so archive/member names always use non-zero ids.
  internString("");

  const std::string archiveName = [&]() {
    const auto filePath = std::filesystem::path(filename);
    const auto baseName = filePath.filename().string();
    if (!baseName.empty())
      return baseName;
    return filename;
  }();
  const uint32_t archiveNameID = internString(archiveName);

  std::unordered_map<uint32_t, uint32_t> memberInputIDByReaderMemberIndex;
  std::unordered_map<uint32_t, ELFFileType>
      memberELFFileTypeByReaderMemberIndex;
  memberInputIDByReaderMemberIndex.reserve(archiveMembers.size());
  memberELFFileTypeByReaderMemberIndex.reserve(archiveMembers.size());
  MapFileData.inputTableRecords.reserve(archiveMembers.size());
  for (const auto &member : archiveMembers) {
    InputTable inputTable{};
    inputTable.member_or_object_file_id = internString(member.member_name);
    inputTable.archive_file_entry_id = archiveNameID;
    inputTable.input_file_size = member.member_size;
    const auto inputID =
        static_cast<uint32_t>(MapFileData.inputTableRecords.size());
    MapFileData.inputTableRecords.push_back(std::move(inputTable));
    memberInputIDByReaderMemberIndex.emplace(member.member_index, inputID);
    memberELFFileTypeByReaderMemberIndex.emplace(member.member_index,
                                                 member.file_type);
  }

  std::unordered_map<std::string, uint64_t> outputSectionIDByName;
  outputSectionIDByName.reserve(archiveSections.size());
  auto getOrCreateOutputSectionID = [&](const ArchiveSectionInfo &section) {
    const auto sectionNameIt = outputSectionIDByName.find(section.section_name);
    if (sectionNameIt != outputSectionIDByName.end())
      return sectionNameIt->second;

    OutputSection outputSection{};
    outputSection.output_section_name_id = internString(section.section_name);
    outputSection.virtual_address = section.virtual_address;
    outputSection.output_section_offset = section.section_offset;
    outputSection.physical_address = section.virtual_address;
    outputSection.output_section_alignment =
        saturateToUInt32(section.section_alignment);
    outputSection.output_section_size = 0;
    outputSection.output_section_type = section.section_type;
    outputSection.output_section_permissions =
        saturateToUInt32(section.section_flags);
    outputSection.section_desc_type = OutputSection::DEFAULT_TYPE;
    outputSection.has_flag = true;
    outputSection.has_lma = false;
    outputSection.has_vma = true;
    outputSection.has_alignment = true;
    outputSection.has_sub_alignment = false;
    outputSection.has_plugin = false;
    outputSection.constraint = OutputSection::NO_CONSTRAINT;
    outputSection.has_region = false;
    outputSection.has_lma_region = false;
    outputSection.has_phdrs = false;
    outputSection.has_fill_expr = false;
    outputSection.output_elf_section_id = MapFileData.outputSections.size();
    outputSection.entry_size = saturateToUInt32(section.entry_size);
    outputSection.link_index = section.link_index;
    outputSection.section_info = section.section_info;
    outputSection.memory_region_vma_id = 0;
    outputSection.memory_region_lma_id = 0;

    const auto outputSectionID = MapFileData.outputSections.size();
    MapFileData.outputSections.push_back(std::move(outputSection));
    outputSectionIDByName.emplace(section.section_name, outputSectionID);
    return outputSectionID;
  };

  auto makeMemberSectionKey = [](uint32_t memberIndex, uint64_t sectionIndex) {
    return (static_cast<uint64_t>(memberIndex) << 32) ^
           (sectionIndex & 0xffffffffULL);
  };

  std::unordered_map<uint64_t, uint64_t> inputSectionIDByMemberSection;
  inputSectionIDByMemberSection.reserve(archiveSections.size());
  MapFileData.inputSections.reserve(archiveSections.size());
  MapFileData.fragments.reserve(archiveSections.size());

  for (const auto &section : archiveSections) {
    const auto memberInputIDIt =
        memberInputIDByReaderMemberIndex.find(section.member_index);
    if (memberInputIDIt == memberInputIDByReaderMemberIndex.end())
      continue;

    const auto memberFileType =
        memberELFFileTypeByReaderMemberIndex.find(section.member_index);
    const bool isRelocatable =
        memberFileType != memberELFFileTypeByReaderMemberIndex.end() &&
        memberFileType->second == ELFFileType::Relocatable;
    if (!isRelocatable && !isAllocatedArchiveSection(section))
      continue;

    uint64_t outputSectionID = std::numeric_limits<uint64_t>::max();
    if (!isRelocatable) {
      outputSectionID = getOrCreateOutputSectionID(section);
      auto &outputSection = MapFileData.outputSections[outputSectionID];
      outputSection.output_section_size += section.section_size;
      outputSection.output_section_permissions |=
          saturateToUInt32(section.section_flags);
      outputSection.output_section_alignment =
          std::max(outputSection.output_section_alignment,
                   saturateToUInt32(section.section_alignment));
      if (outputSection.output_section_type == 0)
        outputSection.output_section_type = section.section_type;
    }

    InputSection inputSection{};
    inputSection.input_section_id = internString(
        section.section_name.empty() ? "<unnamed>" : section.section_name);
    inputSection.virtual_address = section.virtual_address;
    inputSection.physical_address = section.virtual_address;
    inputSection.section_offset = section.section_offset;
    inputSection.section_size = section.section_size;
    inputSection.input_file_id = memberInputIDIt->second;
    inputSection.elf_section_type = section.section_type;
    inputSection.elf_section_flag = saturateToUInt32(section.section_flags);
    inputSection.section_alignment =
        saturateToUInt32(section.section_alignment);
    inputSection.discarded_kind = 0;
    inputSection.section_origin_kind = 0;
    inputSection.entry_size = saturateToUInt32(section.entry_size);
    inputSection.output_section_id = outputSectionID;
    inputSection.link_index = section.link_index;
    inputSection.section_info = section.section_info;
    inputSection.linker_script_rule_id = 0;

    const auto inputSectionID = MapFileData.inputSections.size();
    MapFileData.inputSections.push_back(std::move(inputSection));
    inputSectionIDByMemberSection.emplace(
        makeMemberSectionKey(section.member_index, section.section_index),
        inputSectionID);

    Fragment fragment{};
    fragment.fragment_type = 0;
    fragment.fragment_size = section.section_size;
    fragment.fragment_owning_section_id = inputSectionID;
    MapFileData.fragments.push_back(std::move(fragment));
  }

  MapFileData.resolvedSymbols.reserve(archiveSymbols.size());
  ELFSymbolInfo.reserve(archiveSymbols.size());
  for (const auto &archiveSymbol : archiveSymbols) {
    if (archiveSymbol.symbol_name.empty())
      continue;

    const auto memberInputIDIt =
        memberInputIDByReaderMemberIndex.find(archiveSymbol.member_index);
    if (memberInputIDIt == memberInputIDByReaderMemberIndex.end())
      continue;

    const auto sectionKey = makeMemberSectionKey(archiveSymbol.member_index,
                                                 archiveSymbol.section_index);
    const auto inputSectionIDIt =
        inputSectionIDByMemberSection.find(sectionKey);
    if (inputSectionIDIt == inputSectionIDByMemberSection.end())
      continue;

    Symbol symbol{};
    symbol.symbol_name_id = internString(archiveSymbol.symbol_name);
    symbol.symbol_value = archiveSymbol.value;
    symbol.input_section_id = inputSectionIDIt->second;
    symbol.symbol_size = archiveSymbol.size;
    symbol.input_file_id = memberInputIDIt->second;
    symbol.symbol_binding = symbolBindingFromELF(archiveSymbol.binding);
    setSymbolTypeFlagsFromELFType(symbol, archiveSymbol.type);
    MapFileData.resolvedSymbols.push_back(std::move(symbol));

    SymbolELFInfo symbolInfo{};
    symbolInfo.index = archiveSymbol.symbol_index;
    symbolInfo.name = archiveSymbol.symbol_name;
    symbolInfo.value = archiveSymbol.value;
    symbolInfo.size = archiveSymbol.size;
    symbolInfo.binding_name = archiveSymbol.binding_name;
    symbolInfo.binding = archiveSymbol.binding;
    symbolInfo.type_name = archiveSymbol.type_name;
    symbolInfo.type = archiveSymbol.type;
    symbolInfo.other = archiveSymbol.other;
    symbolInfo.section_index = archiveSymbol.section_index;
    const auto &inputSection =
        MapFileData.inputSections[inputSectionIDIt->second];
    if (const auto *name =
            getAtOrNull(MapFileData.strings,
                        static_cast<size_t>(inputSection.input_section_id)))
      symbolInfo.section_name = *name;
    ELFSymbolInfo.push_back(std::move(symbolInfo));
  }

  if (MapFileData.outputSections.empty() && MapFileData.inputSections.empty())
    return false;

  ELFOutputSectionInfo.reserve(MapFileData.outputSections.size());
  for (const auto &section : MapFileData.outputSections)
    ELFOutputSectionInfo.push_back(
        makeELFOutputSectionInfo(section, MapFileData.strings));

  MapFileData.header.entry_symbol_id = 0;
  rebuildOutputSectionPointers();
  return true;
}

bool DMFX::MapData::populateFromELF(const std::string &filename) const {
  std::vector<DMFX::ELFOutputSectionInfo> elfSections;
  std::vector<DMFX::ELFSymbolInfo> elfSymbols;
  std::vector<DMFX::ELFProgramHeaderInfo> elfProgramHeaders;
  std::string errorMessage;
  ELFFileType elfFileType = ELFFileType::Unknown;
  if (!LLVMELFReader::readFileType(filename, elfFileType, errorMessage))
    return false;
  if (!LLVMELFReader::readOutputSections(filename, elfSections, errorMessage))
    return false;

  LLVMELFReader::readSymbols(filename, elfSymbols, errorMessage);
  LLVMELFReader::readProgramHeaders(filename, elfProgramHeaders, errorMessage);

  clearELFData();
  FileType = elfFileType;
  ELFInputFileName = filename;
  ELFOutputSectionInfo.reserve(elfSections.size());
  ELFSymbolInfo.reserve(elfSymbols.size());
  ELFProgramHeaderInfo.reserve(elfProgramHeaders.size());

  for (const auto &section : elfSections)
    ELFOutputSectionInfo.push_back(makeELFOutputSectionInfo(section));

  for (const auto &symbol : elfSymbols)
    ELFSymbolInfo.push_back(makeELFSymbolInfo(symbol));

  for (const auto &programHeader : elfProgramHeaders)
    ELFProgramHeaderInfo.push_back(makeELFProgramHeaderInfo(programHeader));

  return true;
}
