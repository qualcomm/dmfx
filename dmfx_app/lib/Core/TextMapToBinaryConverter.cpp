//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Core/TextMapToBinaryConverter.h>

#include <bitsery/adapter/buffer.h>
#include <bitsery/bitsery.h>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdint>
#include <fstream>
#include <limits>
#include <map>
#include <regex>
#include <sstream>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace DMFX {
namespace {

using namespace BinarySchema;

constexpr uint32_t discardedKindGarbageCollected = 1;

const std::map<std::string, uint32_t> sectionTypes = {
    {"SHT_NULL", 0},
    {"SHT_PROGBITS", 1},
    {"SHT_SYMTAB", 2},
    {"SHT_STRTAB", 3},
    {"SHT_RELA", 4},
    {"SHT_HASH", 5},
    {"SHT_DYNAMIC", 6},
    {"SHT_NOTE", 7},
    {"SHT_NOBITS", 8},
    {"SHT_REL", 9},
    {"SHT_SHLIB", 10},
    {"SHT_DYNSYM", 11},
    {"SHT_NUM", 12},
    {"SHT_LOPROC", 0x70000000u},
    {"SHT_HIPROC", 0x7fffffffu},
    {"SHT_LOUSER", 0x80000000u},
    {"SHT_HIUSER", 0xffffffffu},
    {"SHT_RISCV_ATTRIBUTES", 0x70000003u},
    {"SHT_HEXAGON_ATTRIBUTES", 0x70000003u},
};

const std::map<std::string, uint32_t> sectionFlags = {
    {"NONE", 0},
    {"SHF_WRITE", 0x1},
    {"SHF_ALLOC", 0x2},
    {"SHF_EXECINSTR", 0x4},
    {"SHF_MERGE", 0x10},
    {"SHF_STRINGS", 0x20},
    {"SHF_INFO_LINK", 0x40},
    {"SHF_LINK_ORDER", 0x80},
    {"SHF_OS_NONCONFORMING", 0x100},
    {"SHF_GROUP", 0x200},
    {"SHF_TLS", 0x400},
    {"SHF_COMPRESSED", 0x800},
    {"SHF_HEX_GPREL", 0x10000000u},
    {"SHF_EXCLUDE", 0x80000000u},
};

struct InputKey {
  std::string archive;
  std::string member;
  std::string section;
  uint64_t outputSection = 0;
  bool garbageCollected = false;

  bool operator<(const InputKey &other) const {
    return std::tie(archive, member, section, outputSection, garbageCollected) <
           std::tie(other.archive, other.member, other.section,
                    other.outputSection, other.garbageCollected);
  }
};

struct ParsedInput {
  InputKey key;
  InputSection section{};
  std::vector<uint64_t> fragmentSizes;
  std::vector<std::pair<uint64_t, std::string>> symbols;
};

struct StringTable {
  std::vector<std::string> values;
  std::unordered_map<std::string, uint32_t> ids;

  StringTable() { getOrInsert(""); }

  uint32_t getOrInsert(const std::string &value) {
    const auto [iterator, inserted] =
        ids.emplace(value, static_cast<uint32_t>(values.size()));
    if (inserted)
      values.push_back(value.substr(0, StringTableEntrySize));
    return iterator->second;
  }
};

std::string trim(std::string value) {
  const auto isNotSpace = [](unsigned char ch) { return !std::isspace(ch); };
  value.erase(value.begin(),
              std::find_if(value.begin(), value.end(), isNotSpace));
  value.erase(std::find_if(value.rbegin(), value.rend(), isNotSpace).base(),
              value.end());
  return value;
}

bool parseUnsigned(std::string_view text, uint64_t &value) {
  int base = 10;
  if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
    base = 16;
    text.remove_prefix(2);
  }
  if (text.empty())
    return false;
  const auto result =
      std::from_chars(text.data(), text.data() + text.size(), value, base);
  return result.ec == std::errc{} && result.ptr == text.data() + text.size();
}

bool parseGnuUnsigned(std::string_view text, uint64_t &value) {
  const std::string cleaned = trim(std::string(text));
  text = cleaned;
  if (cleaned.empty())
    return false;
  if (text.rfind("0x", 0) == 0 || text.rfind("0X", 0) == 0)
    return parseUnsigned(text, value);

  // GNU ld.bfd map numeric fields are hexadecimal, with or without a
  // 0x prefix; a digits-only token such as 401000 is hex, not decimal.
  const int base = 16;
  const auto result =
      std::from_chars(text.data(), text.data() + text.size(), value, base);
  return result.ec == std::errc{} && result.ptr == text.data() + text.size();
}

bool parseUInt32(std::string_view text, uint32_t &value) {
  uint64_t wide = 0;
  if (!parseUnsigned(text, wide) || wide > std::numeric_limits<uint32_t>::max())
    return false;
  value = static_cast<uint32_t>(wide);
  return true;
}

bool parseFlags(const std::string &text, uint32_t &flags,
                std::string &unknownFlag) {
  flags = 0;
  std::stringstream stream(text);
  std::string flag;
  while (std::getline(stream, flag, '|')) {
    flag = trim(flag);
    const auto iterator = sectionFlags.find(flag);
    if (iterator == sectionFlags.end()) {
      unknownFlag = flag;
      return false;
    }
    flags |= iterator->second;
  }
  return true;
}

std::pair<std::string, std::string> splitOwner(const std::string &owner) {
  if (!owner.empty() && owner.back() == ')') {
    // Split at the '(' that introduces the member: the last '(' whose
    // remainder contains no path separator or another '('. This keeps
    // parentheses inside archive paths, e.g.
    // "C:\Program Files (x86)\lib.a(foo.o)".
    for (auto open = owner.rfind('('); open != std::string::npos;) {
      const std::string member =
          owner.substr(open + 1, owner.size() - open - 2);
      if (member.find_first_of("/\\(") == std::string::npos)
        return {member, owner.substr(0, open)};
      if (open == 0)
        break;
      open = owner.rfind('(', open - 1);
    }
  }
  return {owner, ""};
}

bool hasArchitectureName(std::string_view architecture, std::string_view name) {
  return std::search(architecture.begin(), architecture.end(), name.begin(),
                     name.end(), [](char left, char right) {
                       return std::tolower(static_cast<unsigned char>(left)) ==
                              std::tolower(static_cast<unsigned char>(right));
                     }) != architecture.end();
}

void inferArchitectureFromSectionType(MapHeader &header,
                                      std::string_view sectionType) {
  if (!header.architecture_name.empty())
    return;
  if (sectionType == "SHT_HEXAGON_ATTRIBUTES")
    header.architecture_name = "hexagon";
  else if (sectionType == "SHT_RISCV_ATTRIBUTES")
    header.architecture_name = "riscv";
}

void addELFTypes(ELFTypes &types, std::string_view architecture = {}) {
  types.elf_section_types = {{0, "SHT_NULL"},
                             {1, "SHT_PROGBITS"},
                             {2, "SHT_SYMTAB"},
                             {3, "SHT_STRTAB"},
                             {4, "SHT_RELA"},
                             {5, "SHT_HASH"},
                             {6, "SHT_DYNAMIC"},
                             {7, "SHT_NOTE"},
                             {8, "SHT_NOBITS"},
                             {9, "SHT_REL"},
                             {10, "SHT_SHLIB"},
                             {11, "SHT_DYNSYM"},
                             {12, "SHT_NUM"},
                             {0x70000000, "SHT_LOPROC"},
                             {0x7fffffff, "SHT_HIPROC"},
                             {0x80000000, "SHT_LOUSER"},
                             {0xffffffff, "SHT_HIUSER"}};
  types.elf_segment_types = {{0, "PT_NULL"},
                             {1, "PT_LOAD"},
                             {2, "PT_DYNAMIC"},
                             {3, "PT_INTERP"},
                             {4, "PT_NOTE"},
                             {5, "PT_SHLIB"},
                             {6, "PT_PHDR"},
                             {7, "PT_TLS"},
                             {8, "PT_NUM"},
                             {0x60000000, "PT_LOOS"},
                             {0x6474e550, "PT_GNU_EH_FRAME"},
                             {0x6474e551, "PT_GNU_STACK"},
                             {0x6474e552, "PT_GNU_RELRO"},
                             {0x6ffffffa, "PT_SUNWBSS"},
                             {0x6ffffffb, "PT_SUNWSTACK"},
                             {0x6fffffff, "PT_HIOS"},
                             {0x70000000, "PT_LOPROC"},
                             {0x7fffffff, "PT_HIPROC"}};
  types.elf_section_flags = {{0x1, "SHF_WRITE"},
                             {0x2, "SHF_ALLOC"},
                             {0x4, "SHF_EXECINSTR"},
                             {0x00100000, "SHF_RELA_LIVEPATCH"},
                             {0x00200000, "SHF_RO_AFTER_INIT"},
                             {0xf0000000, "SHF_MASKPROC"}};
  types.elf_segment_flags = {{1, "PF_X"},
                             {2, "PF_W"},
                             {4, "PF_R"},
                             {0x0ff00000, "PF_MASKOS"},
                             {0xf0000000, "PF_MASKPROC"}};
  if (hasArchitectureName(architecture, "hexagon")) {
    types.elf_section_types[0x70000003] = "SHT_HEXAGON_ATTRIBUTES";
    types.elf_section_flags[0x10000000] = "SHF_HEX_GPREL";
  } else if (hasArchitectureName(architecture, "riscv")) {
    types.elf_section_types[0x70000003] = "SHT_RISCV_ATTRIBUTES";
  }
}

} // namespace

bool TextMapToBinaryConverter::parse(std::istream &input, MapFile &mapFile,
                                     std::string &errorMessage,
                                     InputFormat format) {
  if (format == InputFormat::GnuLdBfdMap) {
    // Section names need not start with '.' (e.g. a script-defined `ram`
    // output section or a dot-less input section). The structured patterns
    // require address+size/owner fields, so a bare name token is safe there;
    // header-only patterns additionally accept identifier-like names.
    static const std::regex outputPattern(
        R"(^([^\s]+)\s+(0x[0-9a-fA-F]+|[0-9A-Fa-f]+)\s+(0x[0-9a-fA-F]+|[0-9A-Fa-f]+)(?:\s+.*)?$)");
    static const std::regex outputHeaderOnlyPattern(
        R"(^((\.[^\s]*)|([A-Za-z_][^\s]*))\s*$)");
    static const std::regex outputContinuationPattern(
        R"(^\s+(0x[0-9a-fA-F]+|[0-9A-Fa-f]+)\s+(0x[0-9a-fA-F]+|[0-9A-Fa-f]+)(?:\s+.*)?$)");
    static const std::regex inputPattern(
        R"(^\s+([^\s]+)\s+(0x[0-9a-fA-F]+|[0-9A-Fa-f]+)\s+(0x[0-9a-fA-F]+|[0-9A-Fa-f]+)\s+(.+?)\s*$)");
    static const std::regex inputHeaderOnlyPattern(
        R"(^\s+((\.[^\s]*)|([A-Za-z_][^\s]*))\s*$)");
    static const std::regex inputContinuationPattern(
        R"(^\s+(0x[0-9a-fA-F]+|[0-9A-Fa-f]+)\s+(0x[0-9a-fA-F]+|[0-9A-Fa-f]+)\s+(.+?)\s*$)");
    static const std::regex symbolPattern(
        R"(^\s+(0x[0-9a-fA-F]+|[0-9A-Fa-f]+)\s+(.+?)\s*$)");
    static const std::regex fillPattern(
        R"(^\s+\*fill\*\s+(0x[0-9a-fA-F]+|[0-9A-Fa-f]+)\s+(0x[0-9a-fA-F]+|[0-9A-Fa-f]+)(?:\s+([0-9A-Fa-fx]+))?.*$)");

    mapFile = {};
    InformationalMessages = {
        "Complete Segment records are unavailable in GNU ld.bfd maps; "
        "segments were left empty",
        "GNU ld.bfd maps do not provide complete OutputSection metadata. "
        "Unavailable fields were approximated/defaulted for: "
        "output_section_offset, physical_address, "
        "output_section_alignment, output_section_type, "
        "output_section_permissions, section_desc_type, has_flag, has_lma, "
        "has_alignment, has_sub_alignment, has_plugin, constraint, "
        "has_region, has_lma_region, has_phdrs, has_fill_expr, user_lma, "
        "user_vma, user_alignment, sub_alignment, fill_expr, PHDRS, rule_id, "
        "entry_size, segment_id, unmatched_count, link_index, section_info, "
        "memory_region_vma_id, and memory_region_lma_id",
        "InputTable.input_file_size is unavailable in GNU ld.bfd maps and was "
        "left zero",
        "InputSection fields unavailable in GNU ld.bfd maps were left zero: "
        "elf_section_type, elf_section_flag, section_alignment, "
        "section_origin_kind, entry_size, link_index, section_info, and "
        "linker_script_rule_id",
        "Symbol metadata unavailable in GNU ld.bfd maps was left empty: "
        "symbol_size and all symbol type flags",
        "CommonSymbol and Trampoline records are unavailable in GNU ld.bfd "
        "maps and were left empty"};
    StringTable strings;
    mapFile.outputSections.emplace_back();
    mapFile.inputTableRecords.emplace_back();
    mapFile.inputSections.emplace_back();
    mapFile.fragments.emplace_back();
    mapFile.resolvedSymbols.emplace_back();
    addELFTypes(mapFile.elfTypes);

    std::map<std::pair<std::string, std::string>, uint32_t> inputFileIds;
    std::vector<std::pair<std::string, std::string>> loadedInputs;
    std::map<InputKey, size_t> inputIndexes;
    std::vector<ParsedInput> parsedInputs;
    uint64_t currentOutputSection = 0;
    uint64_t nextELFSectionId = 1;
    ParsedInput *currentInput = nullptr;
    bool inLayout = false;
    std::string entrySymbolName;
    std::string pendingOutputSectionName;
    std::string pendingInputSectionName;
    std::string line;
    size_t lineNumber = 0;

    auto fail = [&](const std::string &message) {
      errorMessage = "line " + std::to_string(lineNumber) + ": " + message;
      return false;
    };

    auto getInputFileId = [&](const std::string &member,
                              const std::string &archive) -> uint32_t {
      const auto key = std::make_pair(archive, member);
      if (const auto found = inputFileIds.find(key);
          found != inputFileIds.end())
        return found->second;
      if (!archive.empty()) {
        const auto archiveKey = std::make_pair(archive, std::string{});
        if (inputFileIds.find(archiveKey) == inputFileIds.end()) {
          InputTable archiveRecord{};
          archiveRecord.archive_file_entry_id = strings.getOrInsert(archive);
          inputFileIds[archiveKey] =
              static_cast<uint32_t>(mapFile.inputTableRecords.size());
          mapFile.inputTableRecords.push_back(archiveRecord);
        }
      }
      InputTable record{};
      record.member_or_object_file_id = strings.getOrInsert(member);
      record.archive_file_entry_id =
          archive.empty() ? 0 : strings.getOrInsert(archive);
      const auto id = static_cast<uint32_t>(mapFile.inputTableRecords.size());
      inputFileIds[key] = id;
      mapFile.inputTableRecords.push_back(record);
      return id;
    };

    auto addOutputSection = [&](const std::string &name, std::string_view addr,
                                std::string_view size) -> bool {
      OutputSection section{};
      if (!parseGnuUnsigned(addr, section.virtual_address) ||
          !parseGnuUnsigned(size, section.output_section_size))
        return fail("invalid GNU output-section numeric field");
      section.output_section_name_id = strings.getOrInsert(name);
      // GNU ld.bfd maps do not provide file offsets. Keep this aligned to the
      // VMA so relative offsets remain stable for padding normalization.
      section.output_section_offset = section.virtual_address;
      section.physical_address = section.virtual_address;
      section.section_desc_type = OutputSection::DEFAULT_TYPE;
      section.constraint = OutputSection::NO_CONSTRAINT;
      section.has_vma = true;
      if (section.output_section_size != 0)
        section.output_elf_section_id = nextELFSectionId++;
      mapFile.outputSections.push_back(section);
      currentOutputSection = mapFile.outputSections.size() - 1;
      currentInput = nullptr;
      return true;
    };

    auto addInputSection = [&](const std::string &sectionName,
                               std::string_view addr, std::string_view size,
                               const std::string &ownerText) -> bool {
      const std::string owner = trim(ownerText);
      if (owner.empty() || owner.front() == '*' ||
          owner.rfind("load address", 0) == 0 || owner.rfind("0x", 0) == 0 ||
          owner == "->")
        return true;

      const auto [member, archive] = splitOwner(owner);

      InputKey key{archive, member, sectionName, currentOutputSection, false};
      auto [iterator, inserted] =
          inputIndexes.emplace(key, parsedInputs.size());
      if (inserted) {
        ParsedInput parsed{};
        parsed.key = key;
        parsed.section.output_section_id = currentOutputSection;
        if (!parseGnuUnsigned(addr, parsed.section.virtual_address))
          return fail("invalid GNU input-section address");
        parsed.section.physical_address = parsed.section.virtual_address;
        if (currentOutputSection < mapFile.outputSections.size()) {
          const auto &output = mapFile.outputSections[currentOutputSection];
          if (parsed.section.virtual_address >= output.virtual_address)
            parsed.section.section_offset =
                parsed.section.virtual_address - output.virtual_address;
        }
        parsedInputs.push_back(std::move(parsed));
      }
      currentInput = &parsedInputs[iterator->second];
      uint64_t fragmentSize = 0;
      if (!parseGnuUnsigned(size, fragmentSize))
        return fail("invalid GNU input-section size");
      if (fragmentSize > std::numeric_limits<uint64_t>::max() -
                             currentInput->section.section_size)
        return fail("GNU input-section size overflows uint64_t");
      currentInput->section.section_size += fragmentSize;
      currentInput->fragmentSizes.push_back(fragmentSize);
      return true;
    };

    while (std::getline(input, line)) {
      ++lineNumber;
      if (!line.empty() && line.back() == '\r')
        line.pop_back();
      const std::string trimmed = trim(line);

      if (line.rfind("GNU ld", 0) == 0 && mapFile.header.vendor_name.empty()) {
        mapFile.header.vendor_name = "GNU ld";
        mapFile.header.version_info = trim(line.substr(6));
        continue;
      }

      if (line.rfind("LOAD ", 0) == 0) {
        const std::string owner = trim(line.substr(5));
        if (!owner.empty() && owner.rfind("START GROUP", 0) != 0)
          loadedInputs.push_back(splitOwner(owner));
        continue;
      }

      if (trimmed.rfind("ENTRY(", 0) == 0 && trimmed.back() == ')') {
        entrySymbolName = trimmed.substr(6, trimmed.size() - 7);
        continue;
      }

      if (trimmed == "Linker script and memory map") {
        inLayout = true;
        currentInput = nullptr;
        pendingOutputSectionName.clear();
        pendingInputSectionName.clear();
        continue;
      }

      if (!inLayout)
        continue;

      if (trimmed.empty()) {
        currentInput = nullptr;
        pendingOutputSectionName.clear();
        pendingInputSectionName.clear();
        continue;
      }

      std::smatch match;
      if (std::regex_match(line, match, fillPattern)) {
        OutputSectionPadding padding{};
        uint64_t size = 0;
        if (!parseGnuUnsigned(match[1].str(), padding.start_offset) ||
            !parseGnuUnsigned(match[2].str(), size))
          return fail("invalid GNU fill record");
        if (match[3].matched &&
            !parseGnuUnsigned(match[3].str(), padding.fill_value))
          return fail("invalid GNU fill value");
        padding.output_section_id = currentOutputSection;
        if (currentOutputSection < mapFile.outputSections.size()) {
          const auto &output = mapFile.outputSections[currentOutputSection];
          if (padding.start_offset >= output.virtual_address)
            padding.start_offset -= output.virtual_address;
        }
        if (size > std::numeric_limits<uint64_t>::max() - padding.start_offset)
          return fail("GNU fill range overflows uint64_t");
        padding.end_offset = padding.start_offset + size;
        mapFile.outputSectionPaddings.push_back(padding);
        currentInput = nullptr;
        continue;
      }

      if (std::regex_match(line, match, outputPattern) && !line.empty() &&
          line.front() != ' ' && line.front() != '\t') {
        if (!addOutputSection(match[1].str(), match[2].str(), match[3].str()))
          return false;
        pendingOutputSectionName.clear();
        pendingInputSectionName.clear();
        continue;
      }

      if (!line.empty() && line.front() != ' ' && line.front() != '\t' &&
          std::regex_match(trimmed, match, outputHeaderOnlyPattern)) {
        pendingOutputSectionName = match[1].str();
        currentInput = nullptr;
        continue;
      }

      if (!pendingOutputSectionName.empty() &&
          std::regex_match(line, match, outputContinuationPattern)) {
        if (!addOutputSection(pendingOutputSectionName, match[1].str(),
                              match[2].str()))
          return false;
        pendingOutputSectionName.clear();
        continue;
      }

      if (std::regex_match(line, match, inputPattern)) {
        if (!addInputSection(match[1].str(), match[2].str(), match[3].str(),
                             match[4].str()))
          return false;
        pendingOutputSectionName.clear();
        pendingInputSectionName.clear();
        continue;
      }

      if (std::regex_match(line, match, inputHeaderOnlyPattern)) {
        pendingOutputSectionName.clear();
        pendingInputSectionName = match[1].str();
        currentInput = nullptr;
        continue;
      }

      if (!pendingInputSectionName.empty() &&
          std::regex_match(line, match, inputContinuationPattern)) {
        if (!addInputSection(pendingInputSectionName, match[1].str(),
                             match[2].str(), match[3].str()))
          return false;
        pendingOutputSectionName.clear();
        pendingInputSectionName.clear();
        continue;
      }

      if (currentInput && std::regex_match(line, match, symbolPattern)) {
        uint64_t value = 0;
        if (!parseGnuUnsigned(match[1].str(), value))
          return fail("invalid GNU symbol value");
        const std::string symbolName = trim(match[2].str());
        if (!symbolName.empty() && symbolName.front() != '.' &&
            symbolName.front() != '=' && symbolName.front() != '*')
          currentInput->symbols.emplace_back(value, symbolName);
      }
    }

    if (!input.eof() && input.fail()) {
      errorMessage = "failed while reading GNU map";
      return false;
    }
    if (mapFile.outputSections.size() == 1) {
      errorMessage = "no GNU ld.bfd output-section records found";
      return false;
    }

    for (const auto &[member, archive] : loadedInputs)
      getInputFileId(member, archive);
    for (const auto &parsed : parsedInputs)
      getInputFileId(parsed.key.member, parsed.key.archive);

    std::stable_sort(
        parsedInputs.begin(), parsedInputs.end(),
        [&](const ParsedInput &left, const ParsedInput &right) {
          return inputFileIds[{left.key.archive, left.key.member}] <
                 inputFileIds[{right.key.archive, right.key.member}];
        });

    std::map<std::pair<uint64_t, std::string>, uint64_t> recordedSymbols;
    for (auto &parsed : parsedInputs) {
      parsed.section.input_section_id = strings.getOrInsert(parsed.key.section);
      parsed.section.input_file_id =
          inputFileIds[{parsed.key.archive, parsed.key.member}];
      const auto sectionId =
          static_cast<uint64_t>(mapFile.inputSections.size());
      mapFile.inputSections.push_back(parsed.section);
      for (const auto size : parsed.fragmentSizes) {
        Fragment fragment{};
        fragment.fragment_size = size;
        fragment.fragment_owning_section_id = sectionId;
        mapFile.fragments.push_back(fragment);
      }
      for (const auto &[value, name] : parsed.symbols) {
        const auto key = std::make_pair(value, name);
        if (recordedSymbols.find(key) != recordedSymbols.end())
          continue;
        Symbol symbol{};
        symbol.symbol_name_id = strings.getOrInsert(name);
        symbol.symbol_value = value;
        symbol.input_section_id = sectionId;
        symbol.input_file_id = parsed.section.input_file_id;
        const auto symbolId = mapFile.resolvedSymbols.size();
        recordedSymbols.emplace(key, symbolId);
        mapFile.resolvedSymbols.push_back(symbol);
        if (!entrySymbolName.empty() && name == entrySymbolName)
          mapFile.header.entry_symbol_id = symbolId;
      }
    }

    std::vector<std::string> missingHeaderFields;
    const auto noteMissing = [&](const std::string &name, bool missing) {
      if (missing)
        missingHeaderFields.push_back(name);
    };
    noteMissing("architecture_name", mapFile.header.architecture_name.empty());
    noteMissing("target_vendor_name",
                mapFile.header.target_vendor_name.empty());
    noteMissing("os_name", mapFile.header.os_name.empty());
    noteMissing("link_type", mapFile.header.link_type.empty());
    noteMissing("cpu_arch_version", mapFile.header.cpu_arch_version.empty());
    noteMissing("target_triple", mapFile.header.target_triple.empty());
    noteMissing("address_size", mapFile.header.address_size == 0);
    noteMissing("max_gp_size", mapFile.header.max_gp_size == 0);
    noteMissing("abi_page_size", mapFile.header.abi_page_size == 0);
    noteMissing("linker_command_line",
                mapFile.header.linker_command_line.empty());
    noteMissing("target_emulation", mapFile.header.target_emulation.empty());
    noteMissing("link_launch_directory",
                mapFile.header.link_launch_directory.empty());
    noteMissing("entry_symbol_id", !entrySymbolName.empty() &&
                                       mapFile.header.entry_symbol_id == 0);
    if (!missingHeaderFields.empty()) {
      std::ostringstream message;
      message << "MapHeader fields unavailable in GNU ld.bfd maps were left "
                 "empty: ";
      for (size_t index = 0; index < missingHeaderFields.size(); ++index) {
        if (index != 0)
          message << ", ";
        message << missingHeaderFields[index];
      }
      InformationalMessages.insert(InformationalMessages.begin(),
                                   message.str());
    }

    addELFTypes(mapFile.elfTypes, mapFile.header.architecture_name);
    mapFile.strings = std::move(strings.values);
    return true;
  }

  static const std::regex outputPattern(
      R"(^([^\t]+)\t(0x[0-9a-fA-F]+)\t(0x[0-9a-fA-F]+) # Offset: (0x[0-9a-fA-F]+)(?:, LMA: (0x[0-9a-fA-F]+))?, Alignment: (0x[0-9a-fA-F]+)(?:, SubAlign: (0x[0-9a-fA-F]+))?, Flags: (.*?), Type: ([^,\s]+)(.*)$)");
  static const std::regex inputPattern(
      R"(^(# )?([^\t]+)\t(0x[0-9a-fA-F]+|<GC>)\t(0x[0-9a-fA-F]+)\t(.*?)\t#([^,]+),([^,]+),(\d+).*$)");
  static const std::regex paddingPattern(
      R"(^(PADDING(?:_ALIGNMENT)?)\t(0x[0-9a-fA-F]+)\t(0x[0-9a-fA-F]+)\t(0x[0-9a-fA-F]+)\s*$)");
  static const std::regex symbolPattern(R"(^\t(0x[0-9a-fA-F]+)\t\t(.+?)\s*$)");

  mapFile = {};
  InformationalMessages = {
      "Complete Segment records are unavailable in the text map; segments "
      "were left empty",
      "OutputSection fields unavailable in the text map were left at schema "
      "defaults: section_desc_type, has_plugin, constraint, has_region, "
      "has_lma_region, has_phdrs, has_fill_expr, user_lma, user_vma, "
      "user_alignment, fill_expr, PHDRS, entry_size, segment_id, "
      "unmatched_count, link_index, section_info, memory_region_vma_id, and "
      "memory_region_lma_id",
      "InputTable.input_file_size is unavailable in the text map and was left "
      "zero",
      "InputSection fields unavailable in the text map were left zero: "
      "section_origin_kind, entry_size, link_index, section_info, and "
      "linker_script_rule_id",
      "Symbol metadata unavailable in the text map was left empty: "
      "symbol_size and all symbol type flags",
      "CommonSymbol and Trampoline records are unavailable in the text map "
      "and were left empty"};
  StringTable strings;
  mapFile.outputSections.emplace_back();
  mapFile.inputTableRecords.emplace_back();
  mapFile.inputSections.emplace_back();
  mapFile.fragments.emplace_back();
  mapFile.resolvedSymbols.emplace_back();
  addELFTypes(mapFile.elfTypes);

  std::map<std::pair<std::string, std::string>, uint32_t> inputFileIds;
  std::vector<std::pair<std::string, std::string>> loadedInputs;
  std::map<InputKey, size_t> inputIndexes;
  std::vector<ParsedInput> parsedInputs;
  uint64_t currentOutputSection = 0;
  uint64_t nextELFSectionId = 1;
  ParsedInput *currentInput = nullptr;
  bool inLayout = false;
  std::string entrySymbolName;
  std::string line;
  size_t lineNumber = 0;

  auto fail = [&](const std::string &message) {
    errorMessage = "line " + std::to_string(lineNumber) + ": " + message;
    return false;
  };

  auto getInputFileId = [&](const std::string &member,
                            const std::string &archive) -> uint32_t {
    const auto key = std::make_pair(archive, member);
    if (const auto found = inputFileIds.find(key); found != inputFileIds.end())
      return found->second;
    if (!archive.empty()) {
      const auto archiveKey = std::make_pair(archive, std::string{});
      if (inputFileIds.find(archiveKey) == inputFileIds.end()) {
        InputTable archiveRecord{};
        archiveRecord.archive_file_entry_id = strings.getOrInsert(archive);
        inputFileIds[archiveKey] =
            static_cast<uint32_t>(mapFile.inputTableRecords.size());
        mapFile.inputTableRecords.push_back(archiveRecord);
      }
    }
    InputTable record{};
    record.member_or_object_file_id = strings.getOrInsert(member);
    record.archive_file_entry_id =
        archive.empty() ? 0 : strings.getOrInsert(archive);
    const auto id = static_cast<uint32_t>(mapFile.inputTableRecords.size());
    inputFileIds[key] = id;
    mapFile.inputTableRecords.push_back(record);
    return id;
  };

  while (std::getline(input, line)) {
    ++lineNumber;
    if (!line.empty() && line.back() == '\r')
      line.pop_back();

    constexpr std::string_view linkerPrefix = "# Linker from ";
    constexpr std::string_view llvmPrefix = "# Linker based on LLVM version: ";
    if (line.rfind(linkerPrefix.data(), 0) == 0) {
      const std::string value = line.substr(linkerPrefix.size());
      const auto version = value.rfind(" Version ");
      if (version != std::string::npos) {
        mapFile.header.vendor_name = value.substr(0, version);
        mapFile.header.version_info = value.substr(version + 9);
      }
      continue;
    }
    if (line.rfind(llvmPrefix.data(), 0) == 0) {
      mapFile.header.map_file_major_minor_version =
          line.substr(llvmPrefix.size());
      continue;
    }
    constexpr std::string_view cpuPrefix = "# CPU Architecture Version: ";
    constexpr std::string_view gpPrefix = "# Maximum GP size: ";
    constexpr std::string_view abiPrefix = "# ABI Page Size: ";
    constexpr std::string_view commandPrefix = "# CommandLine : ";
    constexpr std::string_view entryPrefix = "Entry point: ";
    if (line.rfind(cpuPrefix.data(), 0) == 0) {
      mapFile.header.cpu_arch_version = line.substr(cpuPrefix.size());
      continue;
    }
    if (line.rfind(gpPrefix.data(), 0) == 0) {
      if (!parseUInt32(trim(line.substr(gpPrefix.size())),
                       mapFile.header.max_gp_size))
        return fail("invalid maximum GP size");
      continue;
    }
    if (line.rfind(abiPrefix.data(), 0) == 0) {
      if (!parseUInt32(trim(line.substr(abiPrefix.size())),
                       mapFile.header.abi_page_size))
        return fail("invalid ABI page size");
      continue;
    }
    if (line.rfind(commandPrefix.data(), 0) == 0) {
      const std::string commandLine = line.substr(commandPrefix.size());
      if (commandLine.size() <= 1000)
        mapFile.header.linker_command_line = commandLine;
      std::istringstream command(commandLine);
      std::string argument;
      while (command >> argument) {
        if (argument == "-m" && command >> mapFile.header.target_emulation)
          break;
      }
      if (mapFile.header.target_emulation.rfind("elf32", 0) == 0)
        mapFile.header.address_size = 32;
      else if (mapFile.header.target_emulation.rfind("elf64", 0) == 0)
        mapFile.header.address_size = 64;
      if (mapFile.header.target_emulation.find("riscv") != std::string::npos)
        mapFile.header.architecture_name = "riscv";
      else if (mapFile.header.target_emulation.find("aarch64") !=
               std::string::npos)
        mapFile.header.architecture_name = "aarch64";
      else if (mapFile.header.target_emulation.find("hexagon") !=
               std::string::npos)
        mapFile.header.architecture_name = "hexagon";
      continue;
    }
    if (line.rfind(entryPrefix.data(), 0) == 0) {
      entrySymbolName = trim(line.substr(entryPrefix.size()));
      continue;
    }
    if (trim(line) == "# Output Section and Layout") {
      inLayout = true;
      continue;
    }
    if (!inLayout) {
      // LOAD records preserve linker input order. The final parenthesized
      // component is a reproducer path; the preceding text is the logical
      // object or archive(member) name used by layout records.
      if (line.rfind("LOAD ", 0) == 0) {
        std::string value = trim(line.substr(5));
        const auto attributes = value.rfind('[');
        if (attributes != std::string::npos && value.back() == ']')
          value.erase(attributes);
        value = trim(value);
        // Canonical owners are archive(member); reproducer paths appear as
        // archive(member)(path) and should be stripped to the owner prefix.
        const auto reproducer = value.rfind(")(");
        if (reproducer != std::string::npos && value.back() == ')')
          value.erase(reproducer + 1);
        if (!value.empty() && value.rfind("Expression(", 0) != 0)
          loadedInputs.push_back(splitOwner(value));
      }
      continue;
    }

    std::smatch match;
    if (std::regex_match(line, match, outputPattern)) {
      OutputSection section{};
      uint64_t type = 0;
      if (!parseUnsigned(match[2].str(), section.virtual_address) ||
          !parseUnsigned(match[3].str(), section.output_section_size) ||
          !parseUnsigned(match[4].str(), section.output_section_offset) ||
          !parseUInt32(match[6].str(), section.output_section_alignment))
        return fail("invalid output-section numeric field");
      section.output_section_name_id = strings.getOrInsert(match[1].str());
      if (match[5].matched &&
          !parseUnsigned(match[5].str(), section.physical_address))
        return fail("invalid output-section LMA");
      if (const auto typeIt = sectionTypes.find(match[9].str());
          typeIt != sectionTypes.end())
        type = typeIt->second;
      else
        return fail("unknown ELF section type '" + match[9].str() + "'");
      inferArchitectureFromSectionType(mapFile.header, match[9].str());
      section.output_section_type = static_cast<uint32_t>(type);
      std::string unknownFlag;
      if (!parseFlags(match[8].str(), section.output_section_permissions,
                      unknownFlag))
        return fail("unknown ELF section flag '" + unknownFlag + "'");
      section.has_flag = true;
      section.has_vma = true;
      section.has_lma = match[5].matched;
      section.has_alignment = section.output_section_alignment != 0;
      section.has_sub_alignment = match[7].matched;
      if (match[7].matched &&
          !parseUnsigned(match[7].str(), section.sub_alignment))
        return fail("invalid output-section sub-alignment");
      section.section_desc_type = OutputSection::DEFAULT_TYPE;
      section.constraint = OutputSection::NO_CONSTRAINT;
      if (section.output_section_size != 0)
        section.output_elf_section_id = nextELFSectionId++;
      mapFile.outputSections.push_back(section);
      currentOutputSection = mapFile.outputSections.size() - 1;
      currentInput = nullptr;
      continue;
    }

    if (std::regex_match(line, match, paddingPattern)) {
      OutputSectionPadding padding{};
      uint64_t size = 0;
      if (!parseUnsigned(match[2].str(), padding.start_offset) ||
          !parseUnsigned(match[3].str(), size) ||
          !parseUnsigned(match[4].str(), padding.fill_value))
        return fail("invalid padding numeric field");
      padding.output_section_id = currentOutputSection;
      if (currentOutputSection < mapFile.outputSections.size()) {
        const auto &output = mapFile.outputSections[currentOutputSection];
        const uint64_t base = (output.output_section_permissions & 0x2u) != 0
                                  ? output.virtual_address
                                  : output.output_section_offset;
        if (padding.start_offset < base)
          return fail("padding address precedes its output section");
        padding.start_offset -= base;
      }
      if (size > std::numeric_limits<uint64_t>::max() - padding.start_offset)
        return fail("padding range overflows uint64_t");
      padding.end_offset = padding.start_offset + size;
      padding.is_alignment = match[1].str() == "PADDING_ALIGNMENT";
      mapFile.outputSectionPaddings.push_back(padding);
      currentInput = nullptr;
      continue;
    }

    if (std::regex_match(line, match, inputPattern)) {
      const auto [member, archive] = splitOwner(match[5].str());
      if (!loadedInputs.empty() &&
          std::find(loadedInputs.begin(), loadedInputs.end(),
                    std::make_pair(member, archive)) == loadedInputs.end()) {
        // Owner absent from LOAD records (e.g. a plain-object reproducer
        // LOAD whose stripped form does not match): keep the section, in
        // first layout occurrence order, instead of silently dropping it
        // and its following symbols.
        loadedInputs.emplace_back(member, archive);
      }
      InputKey key{archive, member, match[2].str(), currentOutputSection,
                   match[3].str() == "<GC>"};
      auto [iterator, inserted] =
          inputIndexes.emplace(key, parsedInputs.size());
      if (inserted) {
        ParsedInput parsed{};
        parsed.key = key;
        parsed.section.output_section_id = currentOutputSection;
        parsed.section.discarded_kind =
            key.garbageCollected ? discardedKindGarbageCollected : 0;
        const auto typeIt = sectionTypes.find(match[6].str());
        if (typeIt == sectionTypes.end())
          return fail("unknown ELF section type '" + match[6].str() + "'");
        inferArchitectureFromSectionType(mapFile.header, match[6].str());
        parsed.section.elf_section_type = typeIt->second;
        std::string unknownFlag;
        if (!parseFlags(match[7].str(), parsed.section.elf_section_flag,
                        unknownFlag))
          return fail("unknown ELF section flag '" + unknownFlag + "'");
        // Match the plugin, which records only W/A/X for input sections.
        parsed.section.elf_section_flag &= 0x7u;
        if (!parseUInt32(match[8].str(), parsed.section.section_alignment))
          return fail("invalid input-section alignment");
        if (!key.garbageCollected) {
          if (!parseUnsigned(match[3].str(), parsed.section.virtual_address))
            return fail("invalid input-section address");
          parsed.section.physical_address = parsed.section.virtual_address;
          if (currentOutputSection < mapFile.outputSections.size()) {
            const auto &output = mapFile.outputSections[currentOutputSection];
            if (parsed.section.virtual_address >= output.virtual_address) {
              parsed.section.section_offset =
                  parsed.section.virtual_address - output.virtual_address;
              if (output.has_lma)
                parsed.section.physical_address =
                    output.physical_address + parsed.section.section_offset;
            }
          }
        }
        parsedInputs.push_back(std::move(parsed));
      }
      currentInput = &parsedInputs[iterator->second];
      uint64_t fragmentSize = 0;
      if (!parseUnsigned(match[4].str(), fragmentSize))
        return fail("invalid input-section size");
      if (fragmentSize > std::numeric_limits<uint64_t>::max() -
                             currentInput->section.section_size)
        return fail("input-section size overflows uint64_t");
      currentInput->section.section_size += fragmentSize;
      currentInput->fragmentSizes.push_back(fragmentSize);
      continue;
    }

    if (currentInput && std::regex_match(line, match, symbolPattern)) {
      uint64_t value = 0;
      if (!parseUnsigned(match[1].str(), value))
        return fail("invalid symbol value");
      currentInput->symbols.emplace_back(value, trim(match[2].str()));
    }
  }

  if (!input.eof() && input.fail()) {
    errorMessage = "failed while reading text map";
    return false;
  }
  if (mapFile.outputSections.size() == 1) {
    errorMessage = "no ELD output-section records found";
    return false;
  }

  // Build input records after output sections so string IDs follow the same
  // category order as DMFXPlugin. Owners absent from LOAD records are kept
  // in their first layout occurrence order.
  for (const auto &[member, archive] : loadedInputs)
    getInputFileId(member, archive);
  for (const auto &parsed : parsedInputs)
    getInputFileId(parsed.key.member, parsed.key.archive);

  std::stable_sort(parsedInputs.begin(), parsedInputs.end(),
                   [&](const ParsedInput &left, const ParsedInput &right) {
                     return inputFileIds[{left.key.archive, left.key.member}] <
                            inputFileIds[{right.key.archive, right.key.member}];
                   });

  std::map<std::pair<uint64_t, std::string>, uint64_t> recordedSymbols;
  for (auto &parsed : parsedInputs) {
    parsed.section.input_section_id = strings.getOrInsert(parsed.key.section);
    parsed.section.input_file_id =
        inputFileIds[{parsed.key.archive, parsed.key.member}];
    const auto sectionId = static_cast<uint64_t>(mapFile.inputSections.size());
    mapFile.inputSections.push_back(parsed.section);
    for (const auto size : parsed.fragmentSizes) {
      Fragment fragment{};
      fragment.fragment_size = size;
      fragment.fragment_owning_section_id = sectionId;
      mapFile.fragments.push_back(fragment);
    }
    for (const auto &[value, name] : parsed.symbols) {
      const auto key = std::make_pair(value, name);
      if (recordedSymbols.find(key) != recordedSymbols.end())
        continue;
      Symbol symbol{};
      symbol.symbol_name_id = strings.getOrInsert(name);
      symbol.symbol_value = value;
      symbol.input_section_id = sectionId;
      symbol.input_file_id = parsed.section.input_file_id;
      const auto symbolId = mapFile.resolvedSymbols.size();
      recordedSymbols.emplace(key, symbolId);
      mapFile.resolvedSymbols.push_back(symbol);
      if (!entrySymbolName.empty() && name == entrySymbolName)
        mapFile.header.entry_symbol_id = symbolId;
    }
  }

  std::vector<std::string> missingHeaderFields;
  const auto noteMissing = [&](const std::string &name, bool missing) {
    if (missing)
      missingHeaderFields.push_back(name);
  };
  noteMissing("architecture_name", mapFile.header.architecture_name.empty());
  noteMissing("target_vendor_name", mapFile.header.target_vendor_name.empty());
  noteMissing("os_name", mapFile.header.os_name.empty());
  noteMissing("link_type", mapFile.header.link_type.empty());
  noteMissing("cpu_arch_version", mapFile.header.cpu_arch_version.empty());
  noteMissing("target_triple", mapFile.header.target_triple.empty());
  noteMissing("address_size", mapFile.header.address_size == 0);
  noteMissing("max_gp_size", mapFile.header.max_gp_size == 0);
  noteMissing("abi_page_size", mapFile.header.abi_page_size == 0);
  noteMissing("linker_command_line",
              mapFile.header.linker_command_line.empty());
  noteMissing("target_emulation", mapFile.header.target_emulation.empty());
  noteMissing("link_launch_directory",
              mapFile.header.link_launch_directory.empty());
  noteMissing("entry_symbol_id",
              !entrySymbolName.empty() && mapFile.header.entry_symbol_id == 0);
  if (!missingHeaderFields.empty()) {
    std::ostringstream message;
    message << "MapHeader fields unavailable or outside schema limits were "
               "left empty: ";
    for (size_t index = 0; index < missingHeaderFields.size(); ++index) {
      if (index != 0)
        message << ", ";
      message << missingHeaderFields[index];
    }
    InformationalMessages.insert(InformationalMessages.begin(), message.str());
  }

  addELFTypes(mapFile.elfTypes, mapFile.header.architecture_name);
  mapFile.strings = std::move(strings.values);
  return true;
}

const std::vector<std::string> &
TextMapToBinaryConverter::informationalMessages() const {
  return InformationalMessages;
}

std::string
TextMapToBinaryConverter::outputPathFor(const std::string &textMapPath) {
  constexpr std::string_view mapSuffix = ".map";
  if (textMapPath.size() >= mapSuffix.size() &&
      textMapPath.compare(textMapPath.size() - mapSuffix.size(),
                          mapSuffix.size(), mapSuffix) == 0)
    return textMapPath + ".bin";
  return textMapPath + ".map.bin";
}

bool TextMapToBinaryConverter::convert(const std::string &textMapPath,
                                       std::string &binaryMapPath,
                                       std::string &errorMessage,
                                       InputFormat format) {
  std::ifstream input(textMapPath);
  if (!input) {
    errorMessage = "unable to open text map: " + textMapPath;
    return false;
  }

  MapFile mapFile{};
  if (!parse(input, mapFile, errorMessage, format))
    return false;

  BinarySchema::MaxSizes limits{BinarySchema::DefaultStringSize,
                                std::numeric_limits<uint32_t>::max()};
  std::vector<uint8_t> buffer;
  const auto written = bitsery::quickSerialization(
      limits, bitsery::OutputBufferAdapter<std::vector<uint8_t>>(buffer),
      mapFile);

  if (binaryMapPath.empty())
    binaryMapPath = outputPathFor(textMapPath);
  std::ofstream output(binaryMapPath, std::ios::binary | std::ios::trunc);
  if (!output) {
    errorMessage = "unable to open binary map for writing: " + binaryMapPath;
    return false;
  }
  output.write(reinterpret_cast<const char *>(buffer.data()),
               static_cast<std::streamsize>(written));
  if (!output) {
    errorMessage = "failed to write binary map: " + binaryMapPath;
    return false;
  }
  return true;
}

} // namespace DMFX
