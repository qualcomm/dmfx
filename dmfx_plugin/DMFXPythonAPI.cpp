// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "DMFXPlugin.h"
#include <algorithm>
#include <dm/Core/LLVMELFReader.h>
#include <fstream>
#include <limits>
#include <map>
#include <tuple>
#include <type_traits>
#include <utility>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <stdexcept>
#include <string>
#include <vector>

namespace py = pybind11;

namespace {

using DMFXBinary = DMFXPlugin;
using MaxSizes = DMFXBinary::MaxSizes;
using DMFXMapHeader = DMFXBinary::MapHeader;
using DMFXSegment = DMFXBinary::Segment;
using DMFXRule = DMFXBinary::Rule;
using DMFXOutputSection = DMFXBinary::OutputSection;
using DMFXMemoryRegion = DMFXBinary::MemoryRegion;
using DMFXOutputSectionPadding = DMFXBinary::OutputSectionPadding;
using DMFXInputTable = DMFXBinary::InputTable;
using DMFXInputSection = DMFXBinary::InputSection;
using DMFXFragment = DMFXBinary::Fragment;
using DMFXSymbol = DMFXBinary::Symbol;
using DMFXCommonSymbol = DMFXBinary::CommonSymbol;
using DMFXTrampoline = DMFXBinary::Trampoline;
using DMFXLinkerScriptFile = DMFXBinary::LinkerScriptFile;
using DMFXELFTypes = DMFXBinary::ELFTypes;
using DMFXMapFile = DMFXBinary::MapFile;
using DMFXELFOutputSectionInfo = DMFX::ELFOutputSectionInfo;
using DMFXELFSymbolInfo = DMFX::ELFSymbolInfo;
using DMFXELFProgramHeaderInfo = DMFX::ELFProgramHeaderInfo;

MaxSizes getDefaultMaxSizes() {
  MaxSizes max_sizes{};
  max_sizes.string_size = DMFX::BinarySchema::DefaultStringSize;
  max_sizes.vector_size = std::numeric_limits<uint32_t>::max();
  return max_sizes;
}

MaxSizes getMapFileMaxSizes(size_t payloadSize) {
  auto maxSizes = getDefaultMaxSizes();
  maxSizes.vector_size = static_cast<uint32_t>(
      std::min<uint64_t>(payloadSize, std::numeric_limits<uint32_t>::max()));
  return maxSizes;
}

uint32_t saturateToUInt32(uint64_t value) {
  if (value > std::numeric_limits<uint32_t>::max())
    return std::numeric_limits<uint32_t>::max();
  return static_cast<uint32_t>(value);
}

void validateDeserialization(const std::pair<bitsery::ReaderError, bool> &state,
                             const std::string &source_name) {
  if (state.first != bitsery::ReaderError::NoError || !state.second) {
    throw std::runtime_error("Deserialization failed for " + source_name +
                             ": corrupt data or schema mismatch.");
  }
}

// Pre-memoryRegions/linkerScriptFiles wire layout, mirroring the legacy
// fallback in MapData::readBinaryMapFromFile. Keep in sync with
// dmfx_app/lib/Core/MapData.cpp.
struct LegacyMapFile {
  DMFXMapHeader header;
  std::vector<std::string> strings;
  std::vector<DMFXOutputSection> outputSections;
  std::vector<DMFXRule> rules;
  std::vector<DMFXSegment> segments;
  std::vector<DMFXOutputSectionPadding> outputSectionPaddings;
  std::vector<DMFXInputTable> inputTableRecords;
  std::vector<DMFXInputSection> inputSections;
  std::vector<DMFXFragment> fragments;
  std::vector<DMFXSymbol> resolvedSymbols;
  std::vector<DMFXCommonSymbol> commonSymbols;
  std::vector<DMFXTrampoline> trampolines;
  DMFXELFTypes elfTypes;

  template <typename S> void serialize(S &s) {
    s.object(header);
    DMFX::BinarySchema::serializeStringVectorWithMaxElements(s, strings);
    DMFX::BinarySchema::serializeObjectVectorWithMaxElements(s,
                                                             outputSections);
    DMFX::BinarySchema::serializeObjectVectorWithMaxElements(s, rules);
    DMFX::BinarySchema::serializeObjectVectorWithMaxElements(s, segments);
    DMFX::BinarySchema::serializeObjectVectorWithMaxElements(
        s, outputSectionPaddings);
    DMFX::BinarySchema::serializeObjectVectorWithMaxElements(s,
                                                             inputTableRecords);
    DMFX::BinarySchema::serializeObjectVectorWithMaxElements(s, inputSections);
    DMFX::BinarySchema::serializeObjectVectorWithMaxElements(s, fragments);
    DMFX::BinarySchema::serializeObjectVectorWithMaxElements(s,
                                                             resolvedSymbols);
    DMFX::BinarySchema::serializeObjectVectorWithMaxElements(s, commonSymbols);
    DMFX::BinarySchema::serializeObjectVectorWithMaxElements(s, trampolines);
    s.object(elfTypes);
  }
};

// Mirrors validateBinaryMapFile in dmfx_app/lib/Core/MapData.cpp so the
// Python and C++ readers accept/reject the same files.
bool validateMapFileReferences(const DMFXMapFile &mapFile) {
  const size_t stringCount = mapFile.strings.size();
  const size_t outputSectionCount = mapFile.outputSections.size();
  const size_t segmentCount = mapFile.segments.size();
  const size_t ruleCount = mapFile.rules.size();
  const size_t memoryRegionCount = mapFile.memoryRegions.size();
  const size_t inputTableCount = mapFile.inputTableRecords.size();
  const size_t inputSectionCount = mapFile.inputSections.size();
  const size_t resolvedSymbolCount = mapFile.resolvedSymbols.size();

  if (stringCount == 0 &&
      (outputSectionCount != 0 || segmentCount != 0 ||
       !mapFile.outputSectionPaddings.empty() || inputTableCount != 0 ||
       inputSectionCount != 0 || !mapFile.fragments.empty() ||
       resolvedSymbolCount != 0 || !mapFile.commonSymbols.empty() ||
       !mapFile.trampolines.empty() || !mapFile.linkerScriptFiles.empty()))
    return false;

  auto isStringIDValid = [stringCount](uint64_t id) {
    return id < stringCount;
  };
  auto isOutputSectionIDValid = [outputSectionCount](uint64_t id) {
    return id < outputSectionCount;
  };

  if (mapFile.header.entry_symbol_id != 0 &&
      mapFile.header.entry_symbol_id >= resolvedSymbolCount)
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
    if (!isStringIDValid(section.output_section_name_id))
      return false;
    auto regionValid = [memoryRegionCount](uint64_t id) {
      return id == 0 || id < memoryRegionCount;
    };
    if (!regionValid(section.memory_region_vma_id) ||
        !regionValid(section.memory_region_lma_id))
      return false;
    for (const auto segmentID : section.segment_id) {
      if (segmentID >= segmentCount)
        return false;
    }
    for (const auto ruleID : section.rule_id) {
      if (ruleID >= ruleCount)
        return false;
    }
  }
  for (const auto &segment : mapFile.segments) {
    if (!(segment.segment_name_id == 0 ||
          isStringIDValid(segment.segment_name_id)))
      return false;
    for (const auto id : segment.output_section_id) {
      if (!isOutputSectionIDValid(id))
        return false;
    }
  }
  for (const auto &padding : mapFile.outputSectionPaddings) {
    if (!isOutputSectionIDValid(padding.output_section_id))
      return false;
  }
  for (const auto &inputTable : mapFile.inputTableRecords) {
    if (!(inputTable.member_or_object_file_id == 0 ||
          isStringIDValid(inputTable.member_or_object_file_id)) ||
        !(inputTable.archive_file_entry_id == 0 ||
          isStringIDValid(inputTable.archive_file_entry_id)))
      return false;
  }
  for (const auto &inputSection : mapFile.inputSections) {
    if (inputSection.input_file_id >= inputTableCount ||
        !isOutputSectionIDValid(inputSection.output_section_id) ||
        !isStringIDValid(inputSection.input_section_id) ||
        (inputSection.linker_script_rule_id != 0 &&
         inputSection.linker_script_rule_id >= ruleCount))
      return false;
  }
  for (const auto &fragment : mapFile.fragments) {
    if (fragment.fragment_owning_section_id >= inputSectionCount)
      return false;
  }
  for (const auto &symbol : mapFile.resolvedSymbols) {
    if (!isStringIDValid(symbol.symbol_name_id) ||
        symbol.input_file_id >= inputTableCount ||
        (symbol.input_section_id != 0 &&
         symbol.input_section_id >= inputSectionCount))
      return false;
  }
  for (const auto &commonSymbol : mapFile.commonSymbols) {
    if (!isStringIDValid(commonSymbol.common_symbol_id) ||
        !isOutputSectionIDValid(commonSymbol.output_section_id) ||
        commonSymbol.input_file_id >= inputTableCount ||
        commonSymbol.resolved_symbol_id >= resolvedSymbolCount)
      return false;
  }
  for (const auto &trampoline : mapFile.trampolines) {
    if (trampoline.trampoline_symbol_id >= resolvedSymbolCount ||
        trampoline.target_symbol_id >= resolvedSymbolCount ||
        !isOutputSectionIDValid(trampoline.output_section_id))
      return false;
  }
  for (size_t index = 0; index < mapFile.linkerScriptFiles.size(); ++index) {
    if (mapFile.linkerScriptFiles[index].file_id != index)
      return false;
  }
  return true;
}

// Mirrors deduplicateMemoryRegions in MapData.cpp.
void deduplicateMemoryRegions(DMFXMapFile &mapFile) {
  if (mapFile.memoryRegions.empty())
    return;
  using RegionKey = std::tuple<std::string, uint64_t, uint64_t, std::string>;
  std::map<RegionKey, uint32_t> regionIDs;
  std::vector<DMFXMemoryRegion> regions{mapFile.memoryRegions[0]};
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

DMFXMapFile loadMapFileFromPath(const std::string &map_file_path) {
  std::ifstream file(map_file_path, std::ios::in | std::ios::binary);
  if (!file.is_open()) {
    throw std::runtime_error("Unable to open map file: " + map_file_path);
  }

  file.seekg(0, std::ios::end);
  const auto fileSize = static_cast<std::streamoff>(file.tellg());
  if (fileSize <= 0)
    throw std::runtime_error("Map file is empty: " + map_file_path);
  file.seekg(0, std::ios::beg);

  file.seekg(0, std::ios::beg);

  DMFXMapFile map_file;
  auto max_sizes = getMapFileMaxSizes(static_cast<size_t>(fileSize));
  auto state = bitsery::quickDeserialization(
      max_sizes, bitsery::InputStreamAdapter{file}, map_file);
  if (state.first != bitsery::ReaderError::NoError || !state.second) {
    // Legacy wire layout fallback, mirroring MapData.
    file.clear();
    file.seekg(0, std::ios::beg);
    LegacyMapFile legacy;
    auto legacyState = bitsery::quickDeserialization(
        max_sizes, bitsery::InputStreamAdapter{file}, legacy);
    validateDeserialization(legacyState, map_file_path);
    map_file = DMFXMapFile{};
    map_file.header = std::move(legacy.header);
    map_file.strings = std::move(legacy.strings);
    map_file.outputSections = std::move(legacy.outputSections);
    map_file.rules = std::move(legacy.rules);
    map_file.segments = std::move(legacy.segments);
    map_file.outputSectionPaddings = std::move(legacy.outputSectionPaddings);
    map_file.inputTableRecords = std::move(legacy.inputTableRecords);
    map_file.inputSections = std::move(legacy.inputSections);
    map_file.fragments = std::move(legacy.fragments);
    map_file.resolvedSymbols = std::move(legacy.resolvedSymbols);
    map_file.commonSymbols = std::move(legacy.commonSymbols);
    map_file.trampolines = std::move(legacy.trampolines);
    map_file.elfTypes = std::move(legacy.elfTypes);
  }
  if (!validateMapFileReferences(map_file)) {
    throw std::runtime_error("Invalid binary map references in " +
                             map_file_path +
                             ": corrupt data or schema mismatch.");
  }
  deduplicateMemoryRegions(map_file);
  return map_file;
}

std::vector<DMFXELFOutputSectionInfo>
loadELFOutputSectionsFromPath(const std::string &elf_file_path) {
  std::vector<DMFXELFOutputSectionInfo> sections;
  std::string error_message;
  if (!DMFX::LLVMELFReader::readOutputSections(elf_file_path, sections,
                                               error_message)) {
    throw std::runtime_error("Unable to read ELF output sections from " +
                             elf_file_path + ": " + error_message);
  }
  return sections;
}

DMFXOutputSection
makeOutputSectionFromELFInfo(const DMFXELFOutputSectionInfo &section,
                             uint32_t section_name_id) {
  DMFXOutputSection output_section{};
  output_section.output_section_name_id = section_name_id;
  output_section.virtual_address = section.virtual_address;
  output_section.output_section_offset = section.output_section_offset;
  output_section.physical_address = section.virtual_address;
  output_section.output_section_alignment =
      saturateToUInt32(section.output_section_alignment);
  output_section.output_section_size = section.output_section_size;
  output_section.output_section_type = section.output_section_type;
  output_section.output_section_permissions =
      saturateToUInt32(section.output_section_permissions);
  output_section.section_desc_type = DMFXOutputSection::DEFAULT_TYPE;
  output_section.has_flag = true;
  output_section.has_lma = false;
  output_section.has_vma = true;
  output_section.has_alignment = true;
  output_section.has_sub_alignment = false;
  output_section.has_plugin = false;
  output_section.constraint = DMFXOutputSection::NO_CONSTRAINT;
  output_section.has_region = false;
  output_section.has_lma_region = false;
  output_section.has_phdrs = false;
  output_section.has_fill_expr = false;
  output_section.output_elf_section_id = section.index;
  output_section.entry_size = saturateToUInt32(section.entry_size);
  output_section.unmatched_count = 0;
  output_section.link_index = section.link_index;
  output_section.section_info = section.section_info;
  output_section.memory_region_vma_id = 0;
  output_section.memory_region_lma_id = 0;
  return output_section;
}

DMFXMapFile loadELFMapFileFromPath(const std::string &elf_file_path) {
  const auto sections = loadELFOutputSectionsFromPath(elf_file_path);
  DMFXMapFile map_file{};
  map_file.strings.reserve(sections.size());
  map_file.outputSections.reserve(sections.size());

  for (const auto &section : sections) {
    const auto section_name_id = static_cast<uint32_t>(map_file.strings.size());
    map_file.strings.push_back(section.name);
    map_file.outputSections.push_back(
        makeOutputSectionFromELFInfo(section, section_name_id));
  }

  return map_file;
}

std::vector<DMFXELFSymbolInfo>
loadELFSymbolsFromPath(const std::string &elf_file_path) {
  std::vector<DMFXELFSymbolInfo> symbols;
  std::string error_message;
  if (!DMFX::LLVMELFReader::readSymbols(elf_file_path, symbols,
                                        error_message) &&
      error_message.rfind("No symbols parsed", 0) != 0) {
    throw std::runtime_error("Unable to read ELF symbols from " +
                             elf_file_path + ": " + error_message);
  }
  return symbols;
}

std::vector<DMFXELFProgramHeaderInfo>
loadELFProgramHeadersFromPath(const std::string &elf_file_path) {
  std::vector<DMFXELFProgramHeaderInfo> program_headers;
  std::string error_message;
  if (!DMFX::LLVMELFReader::readProgramHeaders(elf_file_path, program_headers,
                                               error_message) &&
      error_message.rfind("No program headers parsed", 0) != 0) {
    throw std::runtime_error("Unable to read ELF program headers from " +
                             elf_file_path + ": " + error_message);
  }
  return program_headers;
}

template <typename T> py::bytes serializeStructToBytes(const T &value) {
  std::vector<uint8_t> buffer;
  auto max_sizes = getDefaultMaxSizes();
  auto written = bitsery::quickSerialization(
      max_sizes, bitsery::OutputBufferAdapter<std::vector<uint8_t>>(buffer),
      value);

  return py::bytes(reinterpret_cast<const char *>(buffer.data()), written);
}

template <typename T>
void deserializeStructFromBytes(T &value, py::bytes data,
                                const std::string &source_name) {
  std::string raw = data;
  std::vector<uint8_t> buffer(raw.begin(), raw.end());
  auto max_sizes = getDefaultMaxSizes();
  auto state = bitsery::quickDeserialization(
      max_sizes,
      bitsery::InputBufferAdapter<std::vector<uint8_t>>{buffer.begin(),
                                                        buffer.size()},
      value);

  validateDeserialization(state, source_name);
  if constexpr (std::is_same_v<T, DMFXMapFile>) {
    if (!validateMapFileReferences(value)) {
      throw std::runtime_error("Invalid binary map references in " +
                               source_name +
                               ": corrupt data or schema mismatch.");
    }
    deduplicateMemoryRegions(value);
  }
}

template <typename T>
void bindByteSerialization(py::class_<T> &cls, const std::string &source_name) {
  cls.def("to_bytes",
          [](const T &self) { return serializeStructToBytes(self); })
      .def("from_bytes", [source_name](T &self, py::bytes data) {
        deserializeStructFromBytes(self, data, source_name);
      });
}

} // namespace

PYBIND11_MODULE(DMFXPy, m) {
  m.doc() = "DMFX Python bindings";

  py::enum_<DMFXOutputSection::SectionDescType>(m, "SectionDescType")
      .value("LOAD", DMFXOutputSection::SectionDescType::LOAD)
      .value("NOLOAD", DMFXOutputSection::SectionDescType::NOLOAD)
      .value("DSECT", DMFXOutputSection::SectionDescType::DSECT)
      .value("COPY", DMFXOutputSection::SectionDescType::COPY)
      .value("INFO", DMFXOutputSection::SectionDescType::INFO)
      .value("OVERLAY", DMFXOutputSection::SectionDescType::OVERLAY)
      .value("PROGBITS", DMFXOutputSection::SectionDescType::PROGBITS)
      .value("COMPRESS_RO", DMFXOutputSection::SectionDescType::COMPRESS_RO)
      .value("COMPRESS_RW", DMFXOutputSection::SectionDescType::COMPRESS_RW)
      .value("UNINIT", DMFXOutputSection::SectionDescType::UNINIT)
      .value("DEFAULT_TYPE", DMFXOutputSection::SectionDescType::DEFAULT_TYPE)
      .export_values();

  py::enum_<DMFXOutputSection::Constraint>(m, "Constraint")
      .value("NO_CONSTRAINT", DMFXOutputSection::Constraint::NO_CONSTRAINT)
      .value("ONLY_IF_RO", DMFXOutputSection::Constraint::ONLY_IF_RO)
      .value("ONLY_IF_RW", DMFXOutputSection::Constraint::ONLY_IF_RW)
      .export_values();

  py::enum_<DMFXRule::RuleKind>(m, "RuleKind")
      .value("DONTMOVE", DMFXRule::RuleKind::DONTMOVE)
      .value("KEEP", DMFXRule::RuleKind::KEEP)
      .value("KEEP_DONTMOVE", DMFXRule::RuleKind::KEEP_DONTMOVE)
      .value("NOKEEP", DMFXRule::RuleKind::NOKEEP)
      .value("SPECIAL_NOKEEP", DMFXRule::RuleKind::SPECIAL_NOKEEP)
      .value("SPECIAL_KEEP", DMFXRule::RuleKind::SPECIAL_KEEP)
      .export_values();

  auto mapHeaderBinding = py::class_<DMFXMapHeader>(m, "MapHeader");
  mapHeaderBinding.def(py::init<>())
      .def_readwrite("vendor_name", &DMFXMapHeader::vendor_name)
      .def_readwrite("version_info", &DMFXMapHeader::version_info)
      .def_readwrite("map_file_major_minor_version",
                     &DMFXMapHeader::map_file_major_minor_version)
      .def_readwrite("architecture_name", &DMFXMapHeader::architecture_name)
      .def_readwrite("target_vendor_name", &DMFXMapHeader::target_vendor_name)
      .def_readwrite("os_name", &DMFXMapHeader::os_name)
      .def_readwrite("link_type", &DMFXMapHeader::link_type)
      .def_readwrite("cpu_arch_version", &DMFXMapHeader::cpu_arch_version)
      .def_readwrite("target_triple", &DMFXMapHeader::target_triple)
      .def_readwrite("address_size", &DMFXMapHeader::address_size)
      .def_readwrite("max_gp_size", &DMFXMapHeader::max_gp_size)
      .def_readwrite("abi_page_size", &DMFXMapHeader::abi_page_size)
      .def_readwrite("linker_command_line", &DMFXMapHeader::linker_command_line)
      .def_readwrite("target_emulation", &DMFXMapHeader::target_emulation)
      .def_readwrite("link_launch_directory",
                     &DMFXMapHeader::link_launch_directory)
      .def_readwrite("entry_symbol_id", &DMFXMapHeader::entry_symbol_id);
  bindByteSerialization(mapHeaderBinding, "MapHeader bytes");

  auto segmentBinding = py::class_<DMFXSegment>(m, "Segment");
  segmentBinding.def(py::init<>())
      .def_readwrite("segment_name_id", &DMFXSegment::segment_name_id)
      .def_readwrite("segment_type", &DMFXSegment::segment_type)
      .def_readwrite("virtual_address", &DMFXSegment::virtual_address)
      .def_readwrite("physical_address", &DMFXSegment::physical_address)
      .def_readwrite("segment_offset", &DMFXSegment::segment_offset)
      .def_readwrite("segment_permissions", &DMFXSegment::segment_permissions)
      .def_readwrite("segment_file_size", &DMFXSegment::segment_file_size)
      .def_readwrite("segment_memory_size", &DMFXSegment::segment_memory_size)
      .def_readwrite("segment_alignment", &DMFXSegment::segment_alignment)
      .def_readwrite("output_section_id", &DMFXSegment::output_section_id);
  bindByteSerialization(segmentBinding, "Segment bytes");

  auto outputSectionBinding = py::class_<DMFXOutputSection>(m, "OutputSection");
  auto memoryRegionBinding = py::class_<DMFXMemoryRegion>(m, "MemoryRegion");
  memoryRegionBinding.def(py::init<>())
      .def_readwrite("memory_region_name_id",
                     &DMFXMemoryRegion::memory_region_name_id)
      .def_readwrite("origin", &DMFXMemoryRegion::origin)
      .def_readwrite("length", &DMFXMemoryRegion::length)
      .def_readwrite("attributes_id", &DMFXMemoryRegion::attributes_id);
  bindByteSerialization(memoryRegionBinding, "MemoryRegion bytes");
  outputSectionBinding.def(py::init<>())
      .def_readwrite("output_section_name_id",
                     &DMFXOutputSection::output_section_name_id)
      .def_readwrite("virtual_address", &DMFXOutputSection::virtual_address)
      .def_readwrite("output_section_offset",
                     &DMFXOutputSection::output_section_offset)
      .def_readwrite("physical_address", &DMFXOutputSection::physical_address)
      .def_readwrite("output_section_alignment",
                     &DMFXOutputSection::output_section_alignment)
      .def_readwrite("output_section_size",
                     &DMFXOutputSection::output_section_size)
      .def_readwrite("output_section_type",
                     &DMFXOutputSection::output_section_type)
      .def_readwrite("output_section_permissions",
                     &DMFXOutputSection::output_section_permissions)
      .def_readwrite("section_desc_type", &DMFXOutputSection::section_desc_type)
      .def_readwrite("has_flag", &DMFXOutputSection::has_flag)
      .def_readwrite("has_lma", &DMFXOutputSection::has_lma)
      .def_readwrite("has_vma", &DMFXOutputSection::has_vma)
      .def_readwrite("has_alignment", &DMFXOutputSection::has_alignment)
      .def_readwrite("has_sub_alignment", &DMFXOutputSection::has_sub_alignment)
      .def_readwrite("has_plugin", &DMFXOutputSection::has_plugin)
      .def_readwrite("constraint", &DMFXOutputSection::constraint)
      .def_readwrite("has_region", &DMFXOutputSection::has_region)
      .def_readwrite("has_lma_region", &DMFXOutputSection::has_lma_region)
      .def_readwrite("has_phdrs", &DMFXOutputSection::has_phdrs)
      .def_readwrite("has_fill_expr", &DMFXOutputSection::has_fill_expr)
      .def_readwrite("user_lma", &DMFXOutputSection::user_lma)
      .def_readwrite("user_vma", &DMFXOutputSection::user_vma)
      .def_readwrite("user_alignment", &DMFXOutputSection::user_alignment)
      .def_readwrite("sub_alignment", &DMFXOutputSection::sub_alignment)
      .def_readwrite("fill_expr", &DMFXOutputSection::fill_expr)
      .def_readwrite("PHDRS", &DMFXOutputSection::PHDRS)
      .def_readwrite("rule_id", &DMFXOutputSection::rule_id)
      .def_readwrite("output_elf_section_id",
                     &DMFXOutputSection::output_elf_section_id)
      .def_readwrite("entry_size", &DMFXOutputSection::entry_size)
      .def_readwrite("segment_id", &DMFXOutputSection::segment_id)
      .def_readwrite("unmatched_count", &DMFXOutputSection::unmatched_count)
      .def_readwrite("link_index", &DMFXOutputSection::link_index)
      .def_readwrite("section_info", &DMFXOutputSection::section_info)
      .def_readwrite("memory_region_vma_id",
                     &DMFXOutputSection::memory_region_vma_id)
      .def_readwrite("memory_region_lma_id",
                     &DMFXOutputSection::memory_region_lma_id);
  bindByteSerialization(outputSectionBinding, "OutputSection bytes");

  auto ruleBinding = py::class_<DMFXRule>(m, "Rule");
  ruleBinding.def(py::init<>())
      .def_readwrite("rule_id", &DMFXRule::rule_id)
      .def_readwrite("output_section_id", &DMFXRule::output_section_id)
      .def_readwrite("rule_string_id", &DMFXRule::rule_string_id)
      .def_readwrite("rule_kind", &DMFXRule::rule_kind)
      .def_readwrite("rule_matched_count", &DMFXRule::rule_matched_count)
      .def_readwrite("matched_time", &DMFXRule::matched_time)
      .def_readwrite("is_internal", &DMFXRule::is_internal)
      .def_readwrite("is_linker_inserted", &DMFXRule::is_linker_inserted)
      .def_readwrite("is_keep", &DMFXRule::is_keep)
      .def_readwrite("has_expressions", &DMFXRule::has_expressions)
      .def_readwrite("does_expression_modify_dot",
                     &DMFXRule::does_expression_modify_dot);
  bindByteSerialization(ruleBinding, "Rule bytes");

  auto outputSectionPaddingBinding =
      py::class_<DMFXOutputSectionPadding>(m, "OutputSectionPadding");
  outputSectionPaddingBinding.def(py::init<>())
      .def_readwrite("start_offset", &DMFXOutputSectionPadding::start_offset)
      .def_readwrite("end_offset", &DMFXOutputSectionPadding::end_offset)
      .def_readwrite("fill_value", &DMFXOutputSectionPadding::fill_value)
      .def_readwrite("output_section_id",
                     &DMFXOutputSectionPadding::output_section_id)
      .def_readwrite("is_alignment", &DMFXOutputSectionPadding::is_alignment);
  bindByteSerialization(outputSectionPaddingBinding,
                        "OutputSectionPadding bytes");

  auto inputTableBinding = py::class_<DMFXInputTable>(m, "InputTable");
  inputTableBinding.def(py::init<>())
      .def_readwrite("member_or_object_file_id",
                     &DMFXInputTable::member_or_object_file_id)
      .def_readwrite("archive_file_entry_id",
                     &DMFXInputTable::archive_file_entry_id)
      .def_readwrite("input_file_size", &DMFXInputTable::input_file_size);
  bindByteSerialization(inputTableBinding, "InputTable bytes");

  auto inputSectionBinding = py::class_<DMFXInputSection>(m, "InputSection");
  inputSectionBinding.def(py::init<>())
      .def_readwrite("input_section_id", &DMFXInputSection::input_section_id)
      .def_readwrite("virtual_address", &DMFXInputSection::virtual_address)
      .def_readwrite("physical_address", &DMFXInputSection::physical_address)
      .def_readwrite("section_offset", &DMFXInputSection::section_offset)
      .def_readwrite("section_size", &DMFXInputSection::section_size)
      .def_readwrite("input_file_id", &DMFXInputSection::input_file_id)
      .def_readwrite("elf_section_type", &DMFXInputSection::elf_section_type)
      .def_readwrite("elf_section_flag", &DMFXInputSection::elf_section_flag)
      .def_readwrite("section_alignment", &DMFXInputSection::section_alignment)
      .def_readwrite("discarded_kind", &DMFXInputSection::discarded_kind)
      .def_readwrite("section_origin_kind",
                     &DMFXInputSection::section_origin_kind)
      .def_readwrite("entry_size", &DMFXInputSection::entry_size)
      .def_readwrite("output_section_id", &DMFXInputSection::output_section_id)
      .def_readwrite("link_index", &DMFXInputSection::link_index)
      .def_readwrite("section_info", &DMFXInputSection::section_info)
      .def_readwrite("linker_script_rule_id",
                     &DMFXInputSection::linker_script_rule_id);
  bindByteSerialization(inputSectionBinding, "InputSection bytes");

  auto fragmentBinding = py::class_<DMFXFragment>(m, "Fragment");
  fragmentBinding.def(py::init<>())
      .def_readwrite("fragment_type", &DMFXFragment::fragment_type)
      .def_readwrite("fragment_size", &DMFXFragment::fragment_size)
      .def_readwrite("fragment_owning_section_id",
                     &DMFXFragment::fragment_owning_section_id);
  bindByteSerialization(fragmentBinding, "Fragment bytes");

  auto symbolBinding = py::class_<DMFXSymbol>(m, "Symbol");
  symbolBinding.def(py::init<>())
      .def_readwrite("symbol_name_id", &DMFXSymbol::symbol_name_id)
      .def_readwrite("symbol_value", &DMFXSymbol::symbol_value)
      .def_readwrite("input_section_id", &DMFXSymbol::input_section_id)
      .def_readwrite("symbol_size", &DMFXSymbol::symbol_size)
      .def_readwrite("input_file_id", &DMFXSymbol::input_file_id)
      .def_readwrite("symbol_binding", &DMFXSymbol::symbol_binding)
      .def_readwrite("is_common", &DMFXSymbol::is_common)
      .def_readwrite("is_no_type", &DMFXSymbol::is_no_type)
      .def_readwrite("is_object_type", &DMFXSymbol::is_object_type)
      .def_readwrite("is_function_type", &DMFXSymbol::is_function_type)
      .def_readwrite("is_section_type", &DMFXSymbol::is_section_type)
      .def_readwrite("is_file_type", &DMFXSymbol::is_file_type);
  bindByteSerialization(symbolBinding, "Symbol bytes");

  auto commonSymbolBinding = py::class_<DMFXCommonSymbol>(m, "CommonSymbol");
  commonSymbolBinding.def(py::init<>())
      .def_readwrite("common_symbol_id", &DMFXCommonSymbol::common_symbol_id)
      .def_readwrite("symbol_size", &DMFXCommonSymbol::symbol_size)
      .def_readwrite("output_section_id", &DMFXCommonSymbol::output_section_id)
      .def_readwrite("is_garbage_collected",
                     &DMFXCommonSymbol::is_garbage_collected)
      .def_readwrite("input_file_id", &DMFXCommonSymbol::input_file_id)
      .def_readwrite("resolved_symbol_id",
                     &DMFXCommonSymbol::resolved_symbol_id);
  bindByteSerialization(commonSymbolBinding, "CommonSymbol bytes");

  auto trampolineBinding = py::class_<DMFXTrampoline>(m, "Trampoline");
  trampolineBinding.def(py::init<>())
      .def_readwrite("trampoline_symbol_id",
                     &DMFXTrampoline::trampoline_symbol_id)
      .def_readwrite("target_symbol_id", &DMFXTrampoline::target_symbol_id)
      .def_readwrite("output_section_id", &DMFXTrampoline::output_section_id);
  bindByteSerialization(trampolineBinding, "Trampoline bytes");

  auto linkerScriptFileBinding =
      py::class_<DMFXLinkerScriptFile>(m, "LinkerScriptFile");
  linkerScriptFileBinding.def(py::init<>())
      .def_readwrite("file_id", &DMFXLinkerScriptFile::file_id)
      .def_readwrite("file_path", &DMFXLinkerScriptFile::file_path)
      .def_readwrite("file_contents", &DMFXLinkerScriptFile::file_contents)
      .def_readwrite("is_found", &DMFXLinkerScriptFile::is_found);
  bindByteSerialization(linkerScriptFileBinding, "LinkerScriptFile bytes");

  auto elfTypesBinding = py::class_<DMFXELFTypes>(m, "ELFTypes");
  elfTypesBinding.def(py::init<>())
      .def_readwrite("elf_section_types", &DMFXELFTypes::elf_section_types)
      .def_readwrite("elf_segment_types", &DMFXELFTypes::elf_segment_types)
      .def_readwrite("elf_section_flags", &DMFXELFTypes::elf_section_flags)
      .def_readwrite("elf_segment_flags", &DMFXELFTypes::elf_segment_flags);
  bindByteSerialization(elfTypesBinding, "ELFTypes bytes");

  py::class_<DMFXELFOutputSectionInfo>(m, "ELFOutputSectionInfo")
      .def(py::init<>())
      .def_readwrite("name", &DMFXELFOutputSectionInfo::name)
      .def_readwrite("index", &DMFXELFOutputSectionInfo::index)
      .def_readwrite("virtual_address",
                     &DMFXELFOutputSectionInfo::virtual_address)
      .def_readwrite("output_section_offset",
                     &DMFXELFOutputSectionInfo::output_section_offset)
      .def_readwrite("output_section_size",
                     &DMFXELFOutputSectionInfo::output_section_size)
      .def_readwrite("output_section_permissions",
                     &DMFXELFOutputSectionInfo::output_section_permissions)
      .def_readwrite("output_section_alignment",
                     &DMFXELFOutputSectionInfo::output_section_alignment)
      .def_readwrite("entry_size", &DMFXELFOutputSectionInfo::entry_size)
      .def_readwrite("output_section_type",
                     &DMFXELFOutputSectionInfo::output_section_type)
      .def_readwrite("link_index", &DMFXELFOutputSectionInfo::link_index)
      .def_readwrite("section_info", &DMFXELFOutputSectionInfo::section_info);

  py::class_<DMFXELFSymbolInfo>(m, "ELFSymbolInfo")
      .def(py::init<>())
      .def_readwrite("index", &DMFXELFSymbolInfo::index)
      .def_readwrite("name", &DMFXELFSymbolInfo::name)
      .def_readwrite("value", &DMFXELFSymbolInfo::value)
      .def_readwrite("size", &DMFXELFSymbolInfo::size)
      .def_readwrite("binding_name", &DMFXELFSymbolInfo::binding_name)
      .def_readwrite("binding", &DMFXELFSymbolInfo::binding)
      .def_readwrite("type_name", &DMFXELFSymbolInfo::type_name)
      .def_readwrite("type", &DMFXELFSymbolInfo::type)
      .def_readwrite("other", &DMFXELFSymbolInfo::other)
      .def_readwrite("section_name", &DMFXELFSymbolInfo::section_name)
      .def_readwrite("section_index", &DMFXELFSymbolInfo::section_index);

  py::class_<DMFXELFProgramHeaderInfo>(m, "ELFProgramHeaderInfo")
      .def(py::init<>())
      .def_readwrite("index", &DMFXELFProgramHeaderInfo::index)
      .def_readwrite("type_name", &DMFXELFProgramHeaderInfo::type_name)
      .def_readwrite("type", &DMFXELFProgramHeaderInfo::type)
      .def_readwrite("offset", &DMFXELFProgramHeaderInfo::offset)
      .def_readwrite("virtual_address",
                     &DMFXELFProgramHeaderInfo::virtual_address)
      .def_readwrite("physical_address",
                     &DMFXELFProgramHeaderInfo::physical_address)
      .def_readwrite("file_size", &DMFXELFProgramHeaderInfo::file_size)
      .def_readwrite("memory_size", &DMFXELFProgramHeaderInfo::memory_size)
      .def_readwrite("flags", &DMFXELFProgramHeaderInfo::flags)
      .def_readwrite("alignment", &DMFXELFProgramHeaderInfo::alignment);

  auto mapFileBinding = py::class_<DMFXMapFile>(m, "MapFile");
  mapFileBinding.def(py::init<>())
      .def_readwrite("header", &DMFXMapFile::header)
      .def_readwrite("strings", &DMFXMapFile::strings)
      .def_readwrite("outputSections", &DMFXMapFile::outputSections)
      .def_readwrite("memoryRegions", &DMFXMapFile::memoryRegions)
      .def_readwrite("rules", &DMFXMapFile::rules)
      .def_readwrite("segments", &DMFXMapFile::segments)
      .def_readwrite("outputSectionPaddings",
                     &DMFXMapFile::outputSectionPaddings)
      .def_readwrite("inputTableRecords", &DMFXMapFile::inputTableRecords)
      .def_readwrite("inputSections", &DMFXMapFile::inputSections)
      .def_readwrite("fragments", &DMFXMapFile::fragments)
      .def_readwrite("resolvedSymbols", &DMFXMapFile::resolvedSymbols)
      .def_readwrite("commonSymbols", &DMFXMapFile::commonSymbols)
      .def_readwrite("trampolines", &DMFXMapFile::trampolines)
      .def_readwrite("linkerScriptFiles", &DMFXMapFile::linkerScriptFiles)
      .def_readwrite("elfTypes", &DMFXMapFile::elfTypes);
  bindByteSerialization(mapFileBinding, "MapFile bytes");

  m.def("load_map_file", [](const std::string &map_file_path) {
    auto map_file = loadMapFileFromPath(map_file_path);
    return py::make_tuple(map_file.header, map_file.outputSections);
  });

  m.def("load_full_map_file", [](const std::string &map_file_path) {
    return loadMapFileFromPath(map_file_path);
  });

  m.def("load_map_header", [](const std::string &map_file_path) {
    return loadMapFileFromPath(map_file_path).header;
  });

  m.def("load_map_strings", [](const std::string &map_file_path) {
    return loadMapFileFromPath(map_file_path).strings;
  });

  m.def("load_output_sections", [](const std::string &map_file_path) {
    return loadMapFileFromPath(map_file_path).outputSections;
  });

  m.def("load_rules", [](const std::string &map_file_path) {
    return loadMapFileFromPath(map_file_path).rules;
  });

  m.def("load_segments", [](const std::string &map_file_path) {
    return loadMapFileFromPath(map_file_path).segments;
  });

  m.def("load_output_section_paddings", [](const std::string &map_file_path) {
    return loadMapFileFromPath(map_file_path).outputSectionPaddings;
  });

  m.def("load_input_table_records", [](const std::string &map_file_path) {
    return loadMapFileFromPath(map_file_path).inputTableRecords;
  });

  m.def("load_input_sections", [](const std::string &map_file_path) {
    return loadMapFileFromPath(map_file_path).inputSections;
  });

  m.def("load_fragments", [](const std::string &map_file_path) {
    return loadMapFileFromPath(map_file_path).fragments;
  });

  m.def("load_resolved_symbols", [](const std::string &map_file_path) {
    return loadMapFileFromPath(map_file_path).resolvedSymbols;
  });

  m.def("load_common_symbols", [](const std::string &map_file_path) {
    return loadMapFileFromPath(map_file_path).commonSymbols;
  });

  m.def("load_trampolines", [](const std::string &map_file_path) {
    return loadMapFileFromPath(map_file_path).trampolines;
  });

  m.def("load_linker_script_files", [](const std::string &map_file_path) {
    return loadMapFileFromPath(map_file_path).linkerScriptFiles;
  });

  m.def("load_memory_regions", [](const std::string &map_file_path) {
    return loadMapFileFromPath(map_file_path).memoryRegions;
  });

  m.def("load_elf_types", [](const std::string &map_file_path) {
    return loadMapFileFromPath(map_file_path).elfTypes;
  });

  m.def("load_elf_map_file", &loadELFMapFileFromPath);

  m.def("load_elf_output_sections", &loadELFOutputSectionsFromPath);

  m.def("load_elf_symbols", &loadELFSymbolsFromPath);

  m.def("load_elf_program_headers", &loadELFProgramHeadersFromPath);
}
