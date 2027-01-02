//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>
#include <dm/Core/TextMapToBinaryConverter.h>
#include <dm/Support/Logger.h>

#include "text2binarymap.h"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

using namespace DMFX;

namespace {

constexpr const char *usage =
    "Usage: dmfx-query [--map-file <path>] [--text-map <path>] "
    "[--gnu-map <path>] [--archive <path>] "
    "[--elf <path>] [-o <path>] [--summary-only]\n";

bool SummaryOnly = false;

void logQueryError(
    const std::string &code, const std::string &message,
    const std::vector<DMFX::Logger::DiagnosticField> &fields = {}) {
  DMFX::Logger logger;
  logger.CriticalDiagnostic(code, message, fields);
}

// Compares paths that may not exist yet, such as a conversion destination.
bool isSameFile(const std::string &left, const std::string &right) {
  std::error_code error;
  if (std::filesystem::equivalent(left, right, error))
    return true;

  const auto resolve = [](const std::string &path) {
    std::error_code resolveError;
    const auto absolutePath = std::filesystem::absolute(path, resolveError);
    return std::filesystem::weakly_canonical(absolutePath, resolveError);
  };
  const auto leftPath = resolve(left);
  return !leftPath.empty() && leftPath == resolve(right);
}

bool rejectOutputOverInput(const std::string &outputPath,
                           const std::vector<std::string> &inputPaths) {
  if (outputPath.empty())
    return false;
  for (const auto &inputPath : inputPaths) {
    if (!inputPath.empty() && isSameFile(outputPath, inputPath)) {
      logQueryError("OutputFileIsInput", "Output file is also an input file.",
                    {{"path", outputPath}, {"input", inputPath}});
      return true;
    }
  }
  return false;
}

class ScopedStreamRedirect {
public:
  explicit ScopedStreamRedirect(std::ostream &stream)
      : Stream(stream), OriginalBuffer(stream.rdbuf()) {}

  ~ScopedStreamRedirect() { restore(); }

  void redirect(std::streambuf *buffer) {
    Stream.rdbuf(buffer);
    Redirected = true;
  }

private:
  void restore() {
    if (!Redirected)
      return;

    Stream.flush();
    Stream.rdbuf(OriginalBuffer);
    Redirected = false;
  }

  std::ostream &Stream;
  std::streambuf *OriginalBuffer = nullptr;
  bool Redirected = false;
};

std::string formatHex(uint64_t value) {
  std::ostringstream stream;
  stream << "0x" << std::hex << value << std::dec;
  return stream.str();
}

std::string formatBool(bool value) { return value ? "true" : "false"; }

std::string joinStringVector(const std::vector<std::string> &values) {
  std::ostringstream stream;
  stream << "[";
  for (size_t index = 0; index < values.size(); ++index) {
    if (index > 0)
      stream << ", ";
    stream << values[index];
  }
  stream << "]";
  return stream.str();
}

std::string joinUInt32Vector(const std::vector<uint32_t> &values) {
  std::ostringstream stream;
  stream << "[";
  for (size_t index = 0; index < values.size(); ++index) {
    if (index > 0)
      stream << ", ";
    stream << values[index];
  }
  stream << "]";
  return stream.str();
}

template <typename T> void printField(const std::string &name, const T &value) {
  std::cout << "  " << std::left << std::setw(28) << name << ": " << value
            << "\n";
}

void printHeading(const std::string &heading) {
  std::cout << "\n==================== " << heading
            << " ====================\n";
}

void printEntryHeading(const std::string &entryName, size_t oneBasedIndex,
                       size_t totalCount) {
  std::cout << "\n-- " << entryName << " [" << oneBasedIndex << "/"
            << totalCount << "] --\n";
}

const char *
sectionDescTypeToString(DMFX::MapData::OutputSection::SectionDescType type) {
  switch (type) {
  case DMFX::MapData::OutputSection::LOAD:
    return "LOAD";
  case DMFX::MapData::OutputSection::NOLOAD:
    return "NOLOAD";
  case DMFX::MapData::OutputSection::DSECT:
    return "DSECT";
  case DMFX::MapData::OutputSection::COPY:
    return "COPY";
  case DMFX::MapData::OutputSection::INFO:
    return "INFO";
  case DMFX::MapData::OutputSection::OVERLAY:
    return "OVERLAY";
  case DMFX::MapData::OutputSection::PROGBITS:
    return "PROGBITS";
  case DMFX::MapData::OutputSection::COMPRESS_RO:
    return "COMPRESS_RO";
  case DMFX::MapData::OutputSection::COMPRESS_RW:
    return "COMPRESS_RW";
  case DMFX::MapData::OutputSection::UNINIT:
    return "UNINIT";
  case DMFX::MapData::OutputSection::DEFAULT_TYPE:
    return "DEFAULT_TYPE";
  }
  return "UNKNOWN";
}

const char *
constraintToString(DMFX::MapData::OutputSection::Constraint constraint) {
  switch (constraint) {
  case DMFX::MapData::OutputSection::NO_CONSTRAINT:
    return "NO_CONSTRAINT";
  case DMFX::MapData::OutputSection::ONLY_IF_RO:
    return "ONLY_IF_RO";
  case DMFX::MapData::OutputSection::ONLY_IF_RW:
    return "ONLY_IF_RW";
  }
  return "UNKNOWN";
}

const char *ruleKindToString(DMFX::MapData::Rule::RuleKind kind) {
  switch (kind) {
  case DMFX::MapData::Rule::DONTMOVE:
    return "DONTMOVE";
  case DMFX::MapData::Rule::KEEP:
    return "KEEP";
  case DMFX::MapData::Rule::KEEP_DONTMOVE:
    return "KEEP_DONTMOVE";
  case DMFX::MapData::Rule::NOKEEP:
    return "NOKEEP";
  case DMFX::MapData::Rule::SPECIAL_NOKEEP:
    return "SPECIAL_NOKEEP";
  case DMFX::MapData::Rule::SPECIAL_KEEP:
    return "SPECIAL_KEEP";
  }
  return "UNKNOWN";
}

void printMapHeader(const DMFX::MapData::MapHeader &header) {
  printHeading("Map Header");
  printField("vendor_name", header.vendor_name);
  printField("version_info", header.version_info);
  printField("map_file_major_minor_version",
             header.map_file_major_minor_version);
  printField("architecture_name", header.architecture_name);
  printField("target_vendor_name", header.target_vendor_name);
  printField("os_name", header.os_name);
  printField("link_type", header.link_type);
  printField("cpu_arch_version", header.cpu_arch_version);
  printField("target_triple", header.target_triple);
  printField("address_size", header.address_size);
  printField("max_gp_size", header.max_gp_size);
  printField("abi_page_size", header.abi_page_size);
  printField("linker_command_line", header.linker_command_line);
  printField("target_emulation", header.target_emulation);
  printField("link_launch_directory", header.link_launch_directory);
  printField("entry_symbol_id", header.entry_symbol_id);
}

void printMapStrings(const DMFX::MapData::MapFile &mapFile) {
  printHeading("Map String Table");
  printField("string_count", mapFile.strings.size());

  if (SummaryOnly)
    return;

  for (size_t index = 0; index < mapFile.strings.size(); ++index)
    std::cout << "  [" << index << "] " << mapFile.strings[index] << "\n";
}

void printMemoryRegions(const DMFX::MapData &mapData,
                        const DMFX::MapData::MapFile &mapFile) {
  printHeading("Map Memory Regions");
  printField("memory_region_count", mapFile.memoryRegions.size());
  if (SummaryOnly)
    return;
  for (size_t index = 0; index < mapFile.memoryRegions.size(); ++index) {
    const auto &region = mapFile.memoryRegions[index];
    printEntryHeading("MemoryRegion", index + 1, mapFile.memoryRegions.size());
    printField("memory_region_name_id", region.memory_region_name_id);
    printField("name", mapData.getStringFromId(region.memory_region_name_id));
    printField("origin", formatHex(region.origin));
    printField("length", formatHex(region.length));
    printField("attributes_id", region.attributes_id);
    printField("attributes", mapData.getStringFromId(region.attributes_id));
  }
}

void printOutputSections(const DMFX::MapData &mapData,
                         const DMFX::MapData::MapFile &mapFile) {
  printHeading("Map Output Sections");
  printField("output_section_count", mapFile.outputSections.size());

  if (SummaryOnly)
    return;

  for (size_t index = 0; index < mapFile.outputSections.size(); ++index) {
    const auto &section = mapFile.outputSections[index];
    printEntryHeading("OutputSection", index + 1,
                      mapFile.outputSections.size());
    printField("output_section_name_id", section.output_section_name_id);
    printField("output_section_name",
               mapData.getStringFromId(section.output_section_name_id));
    printField("virtual_address", formatHex(section.virtual_address));
    printField("output_section_offset",
               formatHex(section.output_section_offset));
    printField("physical_address", formatHex(section.physical_address));
    printField("output_section_alignment",
               formatHex(section.output_section_alignment));
    printField("output_section_size", formatHex(section.output_section_size));
    printField("output_section_type", formatHex(section.output_section_type));
    printField("output_section_type_name",
               mapData.getELFTypeString(section.output_section_type));
    printField("output_section_permissions",
               formatHex(section.output_section_permissions));
    printField("output_section_permission_flags",
               mapData.getFlagString(section.output_section_permissions));
    printField("section_desc_type",
               sectionDescTypeToString(section.section_desc_type));
    printField("has_flag", formatBool(section.has_flag));
    printField("has_lma", formatBool(section.has_lma));
    printField("has_vma", formatBool(section.has_vma));
    printField("has_alignment", formatBool(section.has_alignment));
    printField("has_sub_alignment", formatBool(section.has_sub_alignment));
    printField("has_plugin", formatBool(section.has_plugin));
    printField("constraint", constraintToString(section.constraint));
    printField("has_region", formatBool(section.has_region));
    printField("has_lma_region", formatBool(section.has_lma_region));
    printField("has_phdrs", formatBool(section.has_phdrs));
    printField("has_fill_expr", formatBool(section.has_fill_expr));
    printField("user_lma", formatHex(section.user_lma));
    printField("user_vma", formatHex(section.user_vma));
    printField("user_alignment", formatHex(section.user_alignment));
    printField("sub_alignment", formatHex(section.sub_alignment));
    printField("fill_expr", formatHex(section.fill_expr));
    printField("PHDRS", joinUInt32Vector(section.PHDRS));
    printField("rule_id", joinUInt32Vector(section.rule_id));
    printField("output_elf_section_id", section.output_elf_section_id);
    printField("entry_size", formatHex(section.entry_size));
    printField("segment_id", joinUInt32Vector(section.segment_id));
    printField("unmatched_count", section.unmatched_count);
    printField("link_index", formatHex(section.link_index));
    printField("section_info", formatHex(section.section_info));
    printField("memory_region_vma_id", section.memory_region_vma_id);
    printField("memory_region_lma_id", section.memory_region_lma_id);
  }
}

void printRules(const DMFX::MapData &mapData,
                const DMFX::MapData::MapFile &mapFile) {
  printHeading("Map Linker Script Rules");
  printField("rule_count", mapFile.rules.size());

  if (SummaryOnly)
    return;

  for (size_t index = 0; index < mapFile.rules.size(); ++index) {
    const auto &rule = mapFile.rules[index];
    printEntryHeading("Rule", index + 1, mapFile.rules.size());
    printField("rule_id", rule.rule_id);
    printField("output_section_id", rule.output_section_id);
    if (rule.output_section_id < mapFile.outputSections.size())
      printField(
          "output_section_name",
          mapData.getStringFromId(mapFile.outputSections[rule.output_section_id]
                                      .output_section_name_id));
    else
      printField("output_section_name", std::string{});
    printField("rule_string_id", rule.rule_string_id);
    printField("rule_string", mapData.getStringFromId(rule.rule_string_id));
    printField("rule_kind", ruleKindToString(rule.rule_kind));
    printField("rule_matched_count", rule.rule_matched_count);
    printField("matched_time", rule.matched_time);
    printField("is_internal", formatBool(rule.is_internal));
    printField("is_linker_inserted", formatBool(rule.is_linker_inserted));
    printField("is_keep", formatBool(rule.is_keep));
    printField("has_expressions", formatBool(rule.has_expressions));
    printField("does_expression_modify_dot",
               formatBool(rule.does_expression_modify_dot));
  }
}

void printMapSegments(const DMFX::MapData &mapData) {
  const auto &segments = mapData.getSegmentVector();
  printHeading("Map Segments");
  printField("segment_count", segments.size());

  if (SummaryOnly)
    return;

  for (size_t index = 0; index < segments.size(); ++index) {
    const auto &segment = segments[index];
    printEntryHeading("Segment", index + 1, segments.size());
    printField("segment_name_id", segment.segment_name_id);
    printField("segment_name", mapData.getSegmentName(segment));
    printField("segment_type", formatHex(segment.segment_type));
    printField("segment_type_name",
               mapData.getELFSegmentTypeString(segment.segment_type));
    printField("virtual_address", formatHex(segment.virtual_address));
    printField("physical_address", formatHex(segment.physical_address));
    printField("segment_offset", formatHex(segment.segment_offset));
    printField("segment_permissions", formatHex(segment.segment_permissions));
    printField("segment_permissions_string",
               mapData.getElfSegmentFlagString(segment.segment_permissions));
    printField("segment_file_size", formatHex(segment.segment_file_size));
    printField("segment_memory_size", formatHex(segment.segment_memory_size));
    printField("segment_alignment", formatHex(segment.segment_alignment));
    printField("output_section_id",
               joinUInt32Vector(segment.output_section_id));

    std::vector<std::string> outputSectionNames;
    outputSectionNames.reserve(segment.output_section_id.size());
    const auto &outputSections = mapData.getMapFile().outputSections;
    for (uint32_t outputSectionID : segment.output_section_id) {
      if (outputSectionID < outputSections.size()) {
        outputSectionNames.push_back(mapData.getStringFromId(
            outputSections[outputSectionID].output_section_name_id));
      }
    }
    printField("output_section_names", joinStringVector(outputSectionNames));
  }
}

void printOutputSectionPaddings(const DMFX::MapData::MapFile &mapFile) {
  printHeading("Map Output Section Paddings");
  printField("padding_count", mapFile.outputSectionPaddings.size());

  if (SummaryOnly)
    return;

  for (size_t index = 0; index < mapFile.outputSectionPaddings.size();
       ++index) {
    const auto &padding = mapFile.outputSectionPaddings[index];
    printEntryHeading("Padding", index + 1,
                      mapFile.outputSectionPaddings.size());
    printField("start_offset", formatHex(padding.start_offset));
    printField("end_offset", formatHex(padding.end_offset));
    printField("fill_value", formatHex(padding.fill_value));
    printField("output_section_id", padding.output_section_id);
    printField("is_alignment", formatBool(padding.is_alignment));
  }
}

void printInputTableRecords(const DMFX::MapData &mapData,
                            const DMFX::MapData::MapFile &mapFile) {
  printHeading("Map Input Table Records");
  printField("input_table_record_count", mapFile.inputTableRecords.size());

  if (SummaryOnly)
    return;

  for (size_t index = 0; index < mapFile.inputTableRecords.size(); ++index) {
    const auto &record = mapFile.inputTableRecords[index];
    printEntryHeading("InputTable", index + 1,
                      mapFile.inputTableRecords.size());
    printField("member_or_object_file_id", record.member_or_object_file_id);
    printField("member_or_object_file",
               mapData.getStringFromId(record.member_or_object_file_id));
    printField("archive_file_entry_id", record.archive_file_entry_id);
    printField("archive_file_entry",
               mapData.getStringFromId(record.archive_file_entry_id));
    printField("input_file_size", formatHex(record.input_file_size));
  }
}

void printInputSections(const DMFX::MapData &mapData,
                        const DMFX::MapData::MapFile &mapFile) {
  printHeading("Map Input Sections");
  printField("input_section_count", mapFile.inputSections.size());

  if (SummaryOnly)
    return;

  for (size_t index = 0; index < mapFile.inputSections.size(); ++index) {
    const auto &section = mapFile.inputSections[index];
    printEntryHeading("InputSection", index + 1, mapFile.inputSections.size());
    printField("input_section_id", section.input_section_id);
    printField("input_section_name",
               mapData.getStringFromId(section.input_section_id));
    printField("virtual_address", formatHex(section.virtual_address));
    printField("physical_address", formatHex(section.physical_address));
    printField("section_offset", formatHex(section.section_offset));
    printField("section_size", formatHex(section.section_size));
    printField("input_file_id", section.input_file_id);
    printField("elf_section_type", formatHex(section.elf_section_type));
    printField("elf_section_flag", formatHex(section.elf_section_flag));
    printField("section_alignment", formatHex(section.section_alignment));
    printField("discarded_kind", section.discarded_kind);
    printField("section_origin_kind", section.section_origin_kind);
    printField("entry_size", formatHex(section.entry_size));
    printField("output_section_id", section.output_section_id);
    if (section.output_section_id < mapFile.outputSections.size()) {
      printField("output_section_name",
                 mapData.getStringFromId(
                     mapFile.outputSections[section.output_section_id]
                         .output_section_name_id));
    } else {
      printField("output_section_name", std::string{});
    }
    printField("link_index", formatHex(section.link_index));
    printField("section_info", formatHex(section.section_info));
    printField("linker_script_rule_id", section.linker_script_rule_id);
  }
}

void printFragments(const DMFX::MapData::MapFile &mapFile) {
  printHeading("Map Fragments");
  printField("fragment_count", mapFile.fragments.size());

  if (SummaryOnly)
    return;

  for (size_t index = 0; index < mapFile.fragments.size(); ++index) {
    const auto &fragment = mapFile.fragments[index];
    printEntryHeading("Fragment", index + 1, mapFile.fragments.size());
    printField("fragment_type", fragment.fragment_type);
    printField("fragment_size", formatHex(fragment.fragment_size));
    printField("fragment_owning_section_id",
               fragment.fragment_owning_section_id);
  }
}

void printResolvedSymbols(const DMFX::MapData &mapData,
                          const DMFX::MapData::MapFile &mapFile) {
  printHeading("Map Resolved Symbols");
  printField("resolved_symbol_count", mapFile.resolvedSymbols.size());

  if (SummaryOnly)
    return;

  for (size_t index = 0; index < mapFile.resolvedSymbols.size(); ++index) {
    const auto &symbol = mapFile.resolvedSymbols[index];
    printEntryHeading("ResolvedSymbol", index + 1,
                      mapFile.resolvedSymbols.size());
    printField("symbol_name_id", symbol.symbol_name_id);
    printField("symbol_name", mapData.getSymbolName(symbol));
    printField("symbol_value", formatHex(symbol.symbol_value));
    printField("input_section_id", symbol.input_section_id);
    printField("symbol_size", formatHex(symbol.symbol_size));
    printField("input_file_id", symbol.input_file_id);
    printField("symbol_binding", symbol.symbol_binding);
    printField("symbol_binding_name", mapData.getSymbolBindingString(symbol));
    printField("is_common", formatBool(symbol.is_common));
    printField("is_no_type", formatBool(symbol.is_no_type));
    printField("is_object_type", formatBool(symbol.is_object_type));
    printField("is_function_type", formatBool(symbol.is_function_type));
    printField("is_section_type", formatBool(symbol.is_section_type));
    printField("is_file_type", formatBool(symbol.is_file_type));
  }
}

void printCommonSymbols(const DMFX::MapData &mapData,
                        const DMFX::MapData::MapFile &mapFile) {
  printHeading("Map Common Symbols");
  printField("common_symbol_count", mapFile.commonSymbols.size());

  if (SummaryOnly)
    return;

  for (size_t index = 0; index < mapFile.commonSymbols.size(); ++index) {
    const auto &commonSymbol = mapFile.commonSymbols[index];
    printEntryHeading("CommonSymbol", index + 1, mapFile.commonSymbols.size());
    printField("common_symbol_id", commonSymbol.common_symbol_id);
    printField("symbol_size", formatHex(commonSymbol.symbol_size));
    printField("output_section_id", commonSymbol.output_section_id);
    printField("output_section_name", mapData.getOutputSectionNameFromID(
                                          commonSymbol.output_section_id));
    printField("is_garbage_collected",
               formatBool(commonSymbol.is_garbage_collected));
    printField("input_file_id", commonSymbol.input_file_id);
    printField("input_file_name",
               mapData.getInputFileNameFromID(commonSymbol.input_file_id));
    printField("resolved_symbol_id", commonSymbol.resolved_symbol_id);
    printField("resolved_symbol_name",
               mapData.getSymbolNameFromID(commonSymbol.resolved_symbol_id));
  }
}

void printELFOutputSections(const DMFX::MapData &mapData) {
  const auto &sections = mapData.getELFOutputSectionInfo();
  printHeading("ELF Output Sections");
  printField("elf_output_section_count", sections.size());

  if (SummaryOnly)
    return;

  for (size_t index = 0; index < sections.size(); ++index) {
    const auto &section = sections[index];
    printEntryHeading("ELFOutputSection", index + 1, sections.size());
    printField("index", section.index);
    printField("name", section.name);
    printField("virtual_address", formatHex(section.virtual_address));
    printField("output_section_offset",
               formatHex(section.output_section_offset));
    printField("output_section_size", formatHex(section.output_section_size));
    printField("output_section_type", formatHex(section.output_section_type));
    printField("output_section_type_name",
               mapData.getELFTypeString(section.output_section_type));
    printField("output_section_permissions",
               formatHex(section.output_section_permissions));
    printField("output_section_permission_flags",
               mapData.getFlagString(section.output_section_permissions));
    printField("output_section_alignment",
               formatHex(section.output_section_alignment));
    printField("entry_size", formatHex(section.entry_size));
    printField("link_index", formatHex(section.link_index));
    printField("section_info", formatHex(section.section_info));
  }
}

void printELFSymbols(const DMFX::MapData &mapData) {
  const auto &symbols = mapData.getELFSymbolInfo();
  printHeading("ELF Symbols");
  printField("elf_symbol_count", symbols.size());

  if (SummaryOnly)
    return;

  for (size_t index = 0; index < symbols.size(); ++index) {
    const auto &symbol = symbols[index];
    printEntryHeading("ELFSymbol", index + 1, symbols.size());
    printField("index", symbol.index);
    printField("name", symbol.name);
    printField("value", formatHex(symbol.value));
    printField("size", formatHex(symbol.size));
    printField("binding_name", symbol.binding_name);
    printField("binding", formatHex(symbol.binding));
    printField("type_name", symbol.type_name);
    printField("type", formatHex(symbol.type));
    printField("other", formatHex(symbol.other));
    printField("section_name", symbol.section_name);
    printField("section_index", symbol.section_index);
  }
}

void printELFProgramHeaders(const DMFX::MapData &mapData) {
  const auto &programHeaders = mapData.getELFProgramHeaderInfo();
  printHeading("ELF Program Headers");
  printField("elf_program_header_count", programHeaders.size());

  if (SummaryOnly)
    return;

  for (size_t index = 0; index < programHeaders.size(); ++index) {
    const auto &programHeader = programHeaders[index];
    printEntryHeading("ELFProgramHeader", index + 1, programHeaders.size());
    printField("index", programHeader.index);
    printField("type_name", programHeader.type_name);
    printField("type", formatHex(programHeader.type));
    printField("offset", formatHex(programHeader.offset));
    printField("virtual_address", formatHex(programHeader.virtual_address));
    printField("physical_address", formatHex(programHeader.physical_address));
    printField("file_size", formatHex(programHeader.file_size));
    printField("memory_size", formatHex(programHeader.memory_size));
    printField("flags", formatHex(programHeader.flags));
    printField("flags_string",
               mapData.getElfSegmentFlagString(programHeader.flags));
    printField("alignment", formatHex(programHeader.alignment));
  }
}

} // namespace

int main(int argc, char **argv) {
  std::string mapFilePath;
  std::string textMapFilePath;
  std::string gnuMapFilePath;
  std::string archiveFilePath;
  std::string elfFilePath;
  std::string outputFilePath;

  for (int argIndex = 1; argIndex < argc; ++argIndex) {
    const std::string arg(argv[argIndex]);

    if (arg == "-h" || arg == "--help") {
      std::cout << usage;
      std::cout << "Options:\n";
      std::cout << "  --map-file <path>  Read a binary map file.\n";
      std::cout
          << "  --text-map <path>  Convert and inspect an ELD text map.\n";
      std::cout
          << "  --gnu-map <path>   Convert and inspect a GNU ld.bfd map.\n";
      std::cout << "  --archive <path>   Read a static archive (.a) file.\n";
      std::cout << "  --elf <path>       Read an ELF file.\n";
      std::cout << "  -o, --output <path>  Write query output to a file.\n";
      std::cout << "  --summary-only     Print counts and headings only.\n";
      return 0;
    }

    if (arg == "--summary-only") {
      SummaryOnly = true;
      continue;
    }

    if (arg == "--map-file") {
      if (argIndex + 1 >= argc) {
        logQueryError("CommandLineMissingValue",
                      "Missing value for command-line option.",
                      {{"option", "--map-file"}});
        return 2;
      }
      mapFilePath = argv[++argIndex];
      continue;
    }

    if (arg == "--text-map") {
      if (argIndex + 1 >= argc) {
        logQueryError("CommandLineMissingValue",
                      "Missing value for command-line option.",
                      {{"option", "--text-map"}});
        return 2;
      }
      textMapFilePath = argv[++argIndex];
      continue;
    }

    if (arg == "--gnu-map") {
      if (argIndex + 1 >= argc) {
        logQueryError("CommandLineMissingValue",
                      "Missing value for command-line option.",
                      {{"option", "--gnu-map"}});
        return 2;
      }
      gnuMapFilePath = argv[++argIndex];
      continue;
    }

    if (arg == "--elf") {
      if (argIndex + 1 >= argc) {
        logQueryError("CommandLineMissingValue",
                      "Missing value for command-line option.",
                      {{"option", "--elf"}});
        return 2;
      }
      elfFilePath = argv[++argIndex];
      continue;
    }

    if (arg == "--archive") {
      if (argIndex + 1 >= argc) {
        logQueryError("CommandLineMissingValue",
                      "Missing value for command-line option.",
                      {{"option", "--archive"}});
        return 2;
      }
      archiveFilePath = argv[++argIndex];
      continue;
    }

    if (arg == "-o" || arg == "--output") {
      if (argIndex + 1 >= argc) {
        logQueryError("CommandLineMissingValue",
                      "Missing value for command-line option.",
                      {{"option", arg}});
        return 2;
      }
      outputFilePath = argv[++argIndex];
      continue;
    }

    logQueryError("CommandLineUnknownOption", "Unknown command-line option.",
                  {{"option", arg}});
    std::cerr << usage;
    return 2;
  }

  if (mapFilePath.empty() && textMapFilePath.empty() &&
      gnuMapFilePath.empty() && archiveFilePath.empty() &&
      elfFilePath.empty()) {
    logQueryError("CommandLineInputRequired",
                  "Provide at least one input option.");
    std::cerr << usage;
    return 2;
  }

  const int mapInputCount =
      (!mapFilePath.empty() ? 1 : 0) + (!textMapFilePath.empty() ? 1 : 0) +
      (!gnuMapFilePath.empty() ? 1 : 0) + (!archiveFilePath.empty() ? 1 : 0);
  if (mapInputCount > 1) {
    logQueryError(
        "CommandLineMutuallyExclusive",
        "Map input options are mutually exclusive.",
        {{"options", "--map-file, --text-map, --gnu-map, --archive"}});
    return 2;
  }

  // Check before converting, because the conversion replaces its destination.
  std::vector<std::string> inputPaths{mapFilePath, textMapFilePath,
                                      gnuMapFilePath, archiveFilePath,
                                      elfFilePath};
  for (const auto &convertedPath : {textMapFilePath, gnuMapFilePath}) {
    if (!convertedPath.empty())
      inputPaths.push_back(
          TextMapToBinaryConverter::outputPathFor(convertedPath));
  }
  if (rejectOutputOverInput(outputFilePath, inputPaths))
    return 1;

  if (!textMapFilePath.empty()) {
    if (!createBinaryMap(textMapFilePath, mapFilePath, std::cerr,
                         MapInputFormat::EldText))
      return 1;
  }
  if (!gnuMapFilePath.empty()) {
    if (!createBinaryMap(gnuMapFilePath, mapFilePath, std::cerr,
                         MapInputFormat::GnuLdBfd))
      return 1;
  }

  MapConfig config;
  if (!mapFilePath.empty())
    config.setMapFileName(mapFilePath);
  if (!archiveFilePath.empty())
    config.setArchiveFileName(archiveFilePath);
  if (!elfFilePath.empty())
    config.setELFFileName(elfFilePath);

  DMFX::MapData mapData(&config);
  if (mapData.readBinaryMap() != 0) {
    const std::string option = !mapFilePath.empty()       ? "--map-file"
                               : !archiveFilePath.empty() ? "--archive"
                                                          : "--elf";
    const std::string path = !mapFilePath.empty()       ? mapFilePath
                             : !archiveFilePath.empty() ? archiveFilePath
                                                        : elfFilePath;
    logQueryError("InputReadFailed", "Failed to read input file.",
                  {{"option", option}, {"path", path}});
    return 1;
  }

  // Fallback and companion files are known only after loading.
  if (rejectOutputOverInput(outputFilePath, mapData.getLoadedFiles()))
    return 1;

  // Open the output only after the input has loaded, so a failed run keeps an
  // existing file.
  std::ofstream outputFile;
  ScopedStreamRedirect outputRedirect(std::cout);
  if (!outputFilePath.empty()) {
    outputFile.open(outputFilePath, std::ios::out | std::ios::trunc);
    if (!outputFile.is_open()) {
      logQueryError("OutputFileOpenFailed", "Failed to open output file.",
                    {{"path", outputFilePath}});
      return 1;
    }
    outputRedirect.redirect(outputFile.rdbuf());
  }

  printHeading("Query Request");
  printField("map_file_option",
             mapFilePath.empty() ? std::string("<not provided>") : mapFilePath);
  printField("text_map_option", textMapFilePath.empty()
                                    ? std::string("<not provided>")
                                    : textMapFilePath);
  printField("gnu_map_option", gnuMapFilePath.empty()
                                   ? std::string("<not provided>")
                                   : gnuMapFilePath);
  printField("archive_option", archiveFilePath.empty()
                                   ? std::string("<not provided>")
                                   : archiveFilePath);
  printField("elf_option",
             elfFilePath.empty() ? std::string("<not provided>") : elfFilePath);
  printField("output_option",
             outputFilePath.empty() ? std::string("<stdout>") : outputFilePath);
  printField("summary_only", formatBool(SummaryOnly));

  const auto &mapFile = mapData.getMapFile();
  printMapHeader(mapFile.header);
  printMapStrings(mapFile);
  printMemoryRegions(mapData, mapFile);
  printOutputSections(mapData, mapFile);
  printRules(mapData, mapFile);
  printMapSegments(mapData);
  printOutputSectionPaddings(mapFile);
  printInputTableRecords(mapData, mapFile);
  printInputSections(mapData, mapFile);
  printFragments(mapFile);
  printResolvedSymbols(mapData, mapFile);
  printCommonSymbols(mapData, mapFile);

  printELFOutputSections(mapData);
  printELFSymbols(mapData);
  printELFProgramHeaders(mapData);

  printHeading("Query Complete");

  return 0;
}
