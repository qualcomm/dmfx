//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include "DMFXPlugin.h"
#include "LinkerScript.h"
#include "PluginVersion.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace {

constexpr uint32_t DiscardedKindNone = 0;
constexpr uint32_t DiscardedKindGarbageCollected = 1;
constexpr uint32_t DiscardedKindDiscarded = 2;

constexpr uint32_t FragmentTypeRegular = 0;

constexpr uint32_t SectionOriginDefault = 3;

constexpr uint32_t ELFSectionTypeNull = 0;
constexpr uint32_t ELFSectionTypeProgBits = 1;
constexpr uint32_t ELFSectionTypeNote = 7;
constexpr uint32_t ELFSectionTypeNoBits = 8;

constexpr uint32_t ELFSectionFlagWrite = 0x1;
constexpr uint32_t ELFSectionFlagAlloc = 0x2;
constexpr uint32_t ELFSectionFlagExecInstr = 0x4;

constexpr std::size_t maxStringSize = DMFX::BinarySchema::DefaultStringSize;
constexpr std::size_t maxLinkerScriptContentsSize =
    DMFX::BinarySchema::LinkerScriptContentsSize;

std::string clampString(const std::string &value, std::size_t maxSize) {
  if (value.size() <= maxSize)
    return value;
  return value.substr(0, maxSize);
}

bool hasArchitectureName(std::string_view architecture, std::string_view name) {
  return std::search(architecture.begin(), architecture.end(), name.begin(),
                     name.end(), [](char left, char right) {
                       return std::tolower(static_cast<unsigned char>(left)) ==
                              std::tolower(static_cast<unsigned char>(right));
                     }) != architecture.end();
}

uint32_t getSymbolBinding(const eld::plugin::Symbol &symbol) {
  if (symbol.isLocal())
    return static_cast<uint32_t>(eld::plugin::Symbol::Local);
  if (symbol.isWeak())
    return static_cast<uint32_t>(eld::plugin::Symbol::Weak);
  return static_cast<uint32_t>(eld::plugin::Symbol::Global);
}

DMFX::BinarySchema::Rule::RuleKind
getRuleKind(const eld::plugin::LinkerScriptRule &rule) {
  if (rule.isLinkerInsertedRule())
    return rule.isKeep() ? DMFX::BinarySchema::Rule::SPECIAL_KEEP
                         : DMFX::BinarySchema::Rule::SPECIAL_NOKEEP;
  if (rule.isKeep())
    return rule.canMoveSections() ? DMFX::BinarySchema::Rule::KEEP
                                  : DMFX::BinarySchema::Rule::KEEP_DONTMOVE;
  return rule.canMoveSections() ? DMFX::BinarySchema::Rule::NOKEEP
                                : DMFX::BinarySchema::Rule::DONTMOVE;
}

} // namespace

using namespace eld::plugin;

DMFXPlugin::DMFXPlugin() : eld::plugin::LinkerPlugin("DMFXPlugin") {}

void DMFXPlugin::Init(const std::string &Options) {
  auto Opt = getLinker()->registerCommandLineOption(
      "--dmfx",
      /*hasValue=*/false,
      [&](const std::string &Option, const std::optional<std::string> &Value) {
        UseDMFX = true;
      });
  ELDEXP_REPORT_AND_RETURN_VOID_IF_ERROR(getLinker(), Opt);
}

void DMFXPlugin::ActBeforeSectionMerging() {
  if (!UseDMFX || getLinker()->getLinkerConfig().getMapFileName().empty())
    return;

  inputFileHandles = getLinker()->getInputFiles();
  inputSectionsSnapshot.clear();
  fragments.clear();
  for (const auto &inputFile : inputFileHandles) {
    for (const auto &section : inputFile.getSections()) {
      InputSectionSnapshot snapshot{};
      snapshot.section = section.getSection();
      snapshot.inputFile = section.getInputFile().getInputFile();
      snapshot.name = section.getName();
      snapshot.size = section.getSize();
      snapshot.alignment = section.getAlignment();
      snapshot.isNull = section.isNull();
      snapshot.isProgBits = section.isProgBits();
      snapshot.isNoBits = section.isNoBits();
      snapshot.isNote = section.isNote();
      snapshot.isWritable = section.isWritable();
      snapshot.isAlloc = section.isAlloc();
      snapshot.isCode = section.isCode();
      snapshot.isGarbageCollected = section.isGarbageCollected();
      snapshot.isDiscarded = section.isDiscarded();
      if (const auto entrySize = section.getEntrySize())
        snapshot.entrySize = entrySize.value();

      auto outputSection = section.getOutputSection();
      auto matchedRule = section.getLinkerScriptRule();
      const auto outputSectionAndRule =
          getLinker()->getOutputSectionAndRule(section);
      if (outputSectionAndRule) {
        outputSection = outputSectionAndRule.value().first;
        matchedRule = outputSectionAndRule.value().second;
      }
      snapshot.outputSection = outputSection.getOutputSection();
      snapshot.rule = matchedRule.getRuleContainer();
      inputSectionsSnapshot.push_back(std::move(snapshot));
    }
  }
}

void DMFXPlugin::ActBeforeWritingOutput() {
  MapFileName = getLinker()->getLinkerConfig().getMapFileName();
  if (MapFileName.empty() || !UseDMFX)
    return;
  Layout = std::make_unique<plugin::LayoutWrapper>(*getLinker());
  linker = getLinker();
  recordBinaryMap();
}

void DMFXPlugin::ActBeforePerformingLayout() {
  if (!UseDMFX || getLinker()->getLinkerConfig().getMapFileName().empty())
    return;

  fragments.clear();
  for (std::size_t index = 0; index < inputSectionsSnapshot.size(); ++index) {
    const auto section = plugin::Section{inputSectionsSnapshot[index].section};
    inputSectionsSnapshot[index].offset = section.getOffset();
    for (const auto &chunk : section.getChunks())
      fragments.push_back({section.getSection(), chunk.getSize()});
  }
}

void DMFXPlugin::recordBinaryMap() {
  MaxSizes ms{};
  ms.string_size = DMFX::BinarySchema::DefaultStringSize;
  ms.vector_size = std::numeric_limits<uint32_t>::max();

  StringID = 0;
  StringMap.clear();
  strings.clear();
  OutputSectionID = 0;
  SegmentID = 0;
  InputSectionID = 0;
  InputFileID = 0;
  OutputSectionMap.clear();
  MemoryRegionMap.clear();
  SegmentMap.clear();
  RuleMap.clear();
  InputSectionMap.clear();
  InputFileMap.clear();
  SymbolMap.clear();
  VisitedArchives.clear();
  LinkerScriptFileMap.clear();
  sections.clear();
  memoryRegions.clear();
  rules.clear();
  ruleStrings.clear();
  segments.clear();
  paddings.clear();
  inputFiles.clear();
  inputSections.clear();
  fragmentRecords.clear();
  symbolRecords.clear();
  commonSymbolRecords.clear();
  trampolineRecords.clear();
  linkerScriptFiles.clear();

  MapFile mf;

  mf.header = recordHeader();
  recordLinkerScriptFiles();

  recordStringsSentinel();

  if (!recordMemoryRegions())
    return;

  rules.emplace_back();
  recordOutputSectionSentinel();
  recordOutputSection();
  recordSegments();
  mf.elfTypes = recordELFTypes(mf.header);

  recordInputFileSentinel();
  recordInputSectionSentinel();
  recordFragmentSentinel();
  recordInputFilesSectionsAndFragments();

  recordSymbolSentinel();
  recordSymbols();
  recordTrampolines();

  for (std::size_t ruleID = 1; ruleID < rules.size(); ++ruleID)
    rules[ruleID].rule_string_id = getOrStoreStringID(ruleStrings[ruleID - 1]);

  mf.outputSections = std::move(sections);
  mf.memoryRegions = std::move(memoryRegions);
  mf.rules = std::move(rules);
  mf.segments = std::move(segments);
  mf.outputSectionPaddings = std::move(paddings);
  mf.inputTableRecords = std::move(inputFiles);
  mf.inputSections = std::move(inputSections);
  mf.fragments = std::move(fragmentRecords);
  mf.resolvedSymbols = std::move(symbolRecords);
  mf.commonSymbols = std::move(commonSymbolRecords);
  mf.trampolines = std::move(trampolineRecords);
  mf.linkerScriptFiles = std::move(linkerScriptFiles);

  mf.strings = std::move(strings);

  save(ms, mf);
}

bool DMFXPlugin::recordMemoryRegions() {
  memoryRegions.emplace_back();
  for (const auto &region : linker->getMemoryRegions()) {
    if (MemoryRegionMap.find(region.getMemoryRegion()) != MemoryRegionMap.end())
      continue;
    auto origin = region.getOrigin();
    ELDEXP_REPORT_AND_RETURN_FALSE_IF_ERROR(linker, origin);
    auto length = region.getLength();
    ELDEXP_REPORT_AND_RETURN_FALSE_IF_ERROR(linker, length);

    MemoryRegion record{};
    record.memory_region_name_id = getOrStoreStringID(region.getName());
    record.origin = origin.value();
    record.length = length.value();
    record.attributes_id = getOrStoreStringID(region.getAttributes());
    MemoryRegionMap.emplace(region.getMemoryRegion(), memoryRegions.size());
    memoryRegions.push_back(record);
  }
  return true;
}

void DMFXPlugin::recordLinkerScriptFiles() {
  const std::string commandLine =
      linker->getLinkerConfig().getLinkerCommandline();
  std::istringstream commandLineStream(commandLine);
  std::vector<std::string> arguments;
  std::string argument;
  while (commandLineStream >> argument)
    arguments.push_back(argument);

  std::string rootScript;
  for (std::size_t index = 0; index < arguments.size(); ++index) {
    const std::string &current = arguments[index];
    if (current == "-T" || current == "--script") {
      if (index + 1 < arguments.size())
        rootScript = arguments[++index];
      continue;
    }
    constexpr std::string_view shortScriptOption = "-T=";
    if (current.rfind(shortScriptOption, 0) == 0) {
      rootScript = current.substr(shortScriptOption.size());
      continue;
    }
    if (current.rfind("-T", 0) == 0 && current.size() > 2) {
      rootScript = current.substr(2);
      continue;
    }
    constexpr std::string_view scriptOption = "--script=";
    if (current.rfind(scriptOption, 0) == 0)
      rootScript = current.substr(scriptOption.size());
  }

  if (rootScript.empty())
    return;

  auto resolvedRootScript = linker->findConfigFile(rootScript);
  if (!resolvedRootScript) {
    recordLinkerScriptFile(rootScript, false);
    return;
  }

  const std::string resolvedRootPath = resolvedRootScript.value();
  const std::string rootContents = linker->getFileContents(resolvedRootPath);
  recordLinkerScriptFile(resolvedRootPath);
  if (rootContents.find("INCLUDE") == std::string::npos)
    return;

  auto linkerScript = linker->getLinkerScript();
  recordLinkerScriptCommands(linkerScript.getCommands());
}

void DMFXPlugin::recordLinkerScriptCommands(
    const std::vector<eld::plugin::Script::ScriptCommand *> &commands) {
  for (auto *command : commands) {
    if (!command)
      continue;

    if (command->isInclude()) {
      const auto include = command->getInclude();
      const std::string fileName = include.getFileName();
      auto resolvedFile = linker->findConfigFile(fileName);
      if (resolvedFile)
        recordLinkerScriptFile(resolvedFile.value());
      else if (include.isOptional())
        recordLinkerScriptFile(fileName, false);
    }

    if (command->hasMoreCommands())
      recordLinkerScriptCommands(command->getCommands());
  }
}

void DMFXPlugin::recordLinkerScriptFile(const std::string &filePath,
                                        bool isFound) {
  if (filePath.empty() || LinkerScriptFileMap.count(filePath))
    return;

  LinkerScriptFile file{};
  file.file_id = linkerScriptFiles.size();
  file.file_path = clampString(filePath, maxStringSize);
  file.file_contents = isFound ? clampString(linker->getFileContents(filePath),
                                             maxLinkerScriptContentsSize)
                               : "";
  file.is_found = isFound;
  LinkerScriptFileMap.insert({filePath, file.file_id});
  linkerScriptFiles.push_back(std::move(file));
}

DMFXPlugin::MapHeader DMFXPlugin::recordHeader() {
  const eld::plugin::MapHeader &header = Layout->getMapHeader();
  const eld::plugin::LinkerConfig linkerConfig = linker->getLinkerConfig();

  MapHeader mhdr{};
  mhdr.vendor_name = clampString(header.getVendorName(), maxStringSize);
  mhdr.version_info = clampString(header.getVendorVersion(), maxStringSize);
  mhdr.map_file_major_minor_version =
      clampString(header.getELDVersion(), maxStringSize);
  mhdr.architecture_name =
      clampString(linkerConfig.getArchName(), maxStringSize);
  mhdr.target_vendor_name =
      clampString(linkerConfig.getTargetVendorName(), maxStringSize);
  mhdr.os_name = clampString(linkerConfig.getOSName(), maxStringSize);
  mhdr.link_type = clampString(linkerConfig.isDynamicLink()
                                   ? (linkerConfig.hasBSymbolic()
                                          ? "Dynamic and Bsymbolic set"
                                          : "Dynamic and Bsymbolic not set")
                                   : "Static",
                               maxStringSize);
  mhdr.cpu_arch_version =
      clampString(linkerConfig.getTargetCPU(), maxStringSize);
  mhdr.target_triple =
      clampString(linkerConfig.getTargetTriple(), maxStringSize);
  mhdr.address_size = linkerConfig.isAddressSize64Bits()
                          ? 64u
                          : (linkerConfig.isAddressSize32Bits() ? 32u : 0u);
  mhdr.max_gp_size = linkerConfig.getMaxGPSize();
  mhdr.abi_page_size = Layout->getABIPageSize();
  mhdr.linker_command_line =
      clampString(linkerConfig.getLinkerCommandline(), maxStringSize);
  mhdr.target_emulation =
      clampString(Layout->getTargetEmulation(), maxStringSize);
  mhdr.link_launch_directory =
      clampString(linkerConfig.getLinkLaunchDirectory(), maxStringSize);
  mhdr.entry_symbol_id = 0;
  return mhdr;
}

void DMFXPlugin::recordStringsSentinel() { getOrStoreStringID(""); }

uint32_t DMFXPlugin::getOrStoreStringID(const std::string &name) {
  if (StringMap.insert({name, StringID}).second) {
    strings.push_back(name);
    return StringID++;
  } else
    return StringMap[name];
}

void DMFXPlugin::recordOutputSectionSentinel() {
  OutputSection os{};
  os.output_section_name_id = 0;
  sections.push_back(os);
  OutputSectionID = 1;
}

void DMFXPlugin::recordOutputSection() {
  auto outputSectionsExpected = linker->getAllOutputSections();
  if (!outputSectionsExpected) {
    return;
  }

  std::vector<plugin::OutputSection> outputSections =
      std::move(outputSectionsExpected.value());
  for (auto &S : outputSections) {
    const bool isLinkerSentinel =
        S.getName().empty() && S.getSize() == 0 && S.getIndex() == 0;
    if (isLinkerSentinel)
      continue;

    const uint32_t outputSectionID = OutputSectionID++;
    OutputSectionMap.insert({S.getOutputSection(), outputSectionID});
    OutputSection os{};
    os.output_section_name_id = 0;
    os.output_section_name_id = getOrStoreStringID(S.getName());
    os.output_section_alignment = S.getAlignment();

    auto outputSectionOffset = S.getOffset();
    if (outputSectionOffset) {
      os.output_section_offset = outputSectionOffset.value();
    }

    auto va = S.getVirtualAddress(*linker);
    bool hasVMA = static_cast<bool>(va);
    if (va) {
      os.virtual_address = va.value();
    }

    auto pa = S.getPhysicalAddress(*linker);
    bool hasLMA = static_cast<bool>(pa);
    if (pa) {
      os.physical_address = pa.value();
    }

    const bool isAllocSection = (S.getFlags() & ELFSectionFlagAlloc) != 0;
    if (!isAllocSection) {
      if (outputSectionOffset) {
        os.virtual_address = outputSectionOffset.value();
      }
      os.physical_address = 0;
      hasVMA = true;
      hasLMA = false;
    } else if (!va || !pa) {
      auto loadSegment = S.getLoadSegment(*linker);
      if (loadSegment && loadSegment.value() && outputSectionOffset) {
        auto segment = loadSegment.value().value();
        uint64_t sectionOffset = outputSectionOffset.value();
        uint64_t segmentOffset = segment.getOffset();
        if (sectionOffset >= segmentOffset) {
          uint64_t sectionOffsetInSegment = sectionOffset - segmentOffset;
          if (!va) {
            os.virtual_address =
                segment.getVirtualAddress() + sectionOffsetInSegment;
          }
          if (!pa) {
            os.physical_address =
                segment.getPhysicalAddress() + sectionOffsetInSegment;
          }
        }
      }

      if ((!va || !pa) && outputSectionOffset) {
        auto segmentsExpected = S.getSegments(*linker);
        if (segmentsExpected) {
          for (const auto &segment : segmentsExpected.value()) {
            const uint64_t sectionOffset = outputSectionOffset.value();
            const uint64_t segmentOffset = segment.getOffset();
            if (sectionOffset < segmentOffset ||
                sectionOffset - segmentOffset > segment.getMemorySize())
              continue;

            const uint64_t sectionOffsetInSegment =
                sectionOffset - segmentOffset;
            if (!va)
              os.virtual_address =
                  segment.getVirtualAddress() + sectionOffsetInSegment;
            if (!pa)
              os.physical_address =
                  segment.getPhysicalAddress() + sectionOffsetInSegment;
            break;
          }
        }
      }
    }

    os.output_section_size = S.getSize();
    os.output_section_type = S.getType();
    os.output_section_permissions = S.getFlags();
    os.has_flag = true;
    os.has_vma = hasVMA;
    os.has_lma = hasLMA;
    os.has_alignment = os.output_section_alignment != 0;
    os.section_desc_type = OutputSection::DEFAULT_TYPE;
    os.constraint = OutputSection::NO_CONSTRAINT;
    os.output_elf_section_id = os.output_section_size == 0 ? 0 : S.getIndex();

    const auto vmaRegion = S.getVMAMemoryRegion();
    const auto lmaRegion = S.getLMAMemoryRegion();
    if (vmaRegion) {
      os.memory_region_vma_id = MemoryRegionMap.at(vmaRegion.getMemoryRegion());
      os.has_region = true;
    }
    if (lmaRegion) {
      os.memory_region_lma_id = MemoryRegionMap.at(lmaRegion.getMemoryRegion());
      os.has_lma_region = true;
    }

    for (const auto &rule : S.getLinkerScriptRules())
      os.rule_id.push_back(recordRule(rule, outputSectionID));

    sections.push_back(os);

    for (auto &padding : Layout->getPaddings(S))
      recordOutputSectionPadding(padding, S);
  }
}

uint32_t DMFXPlugin::recordRule(const eld::plugin::LinkerScriptRule &rule,
                                uint64_t outputSectionID) {
  if (!rule)
    return 0;

  const void *ruleHandle = rule.getRuleContainer();
  const auto existingRule = RuleMap.find(ruleHandle);
  if (existingRule != RuleMap.end())
    return existingRule->second;

  const uint32_t ruleID = rules.size();
  RuleMap.insert({ruleHandle, ruleID});

  Rule ruleRecord{};
  ruleRecord.rule_id = ruleID;
  ruleRecord.output_section_id = outputSectionID;
  ruleStrings.push_back(rule.asString());
  ruleRecord.rule_kind = getRuleKind(rule);
  ruleRecord.is_linker_inserted = rule.isLinkerInsertedRule();
  ruleRecord.is_keep = rule.isKeep();
  ruleRecord.has_expressions = rule.hasExpressions();
  ruleRecord.does_expression_modify_dot = rule.doesExpressionModifyDot();

  const auto inputSectionSpec = rule.getInputSectionSpec();
  if (inputSectionSpec) {
    ruleRecord.rule_matched_count = inputSectionSpec.getNumRuleMatches();
    ruleRecord.matched_time = inputSectionSpec.getMatchTime();
    ruleRecord.is_internal = inputSectionSpec.isInternal();
  }

  rules.push_back(ruleRecord);
  return ruleID;
}

void DMFXPlugin::recordSegments() {
  std::vector<plugin::Segment> segmentTable;
  auto segmentTableExpected = linker->getSegmentTable();
  if (segmentTableExpected)
    segmentTable = std::move(segmentTableExpected.value());

  if (segmentTable.empty()) {
    auto outputSectionsExpected = linker->getAllOutputSections();
    if (outputSectionsExpected) {
      std::unordered_set<const void *> seenSegments;
      for (const auto &outputSection : outputSectionsExpected.value()) {
        auto outputSegmentsExpected = outputSection.getSegments(*linker);
        if (!outputSegmentsExpected)
          continue;

        for (auto &segment : outputSegmentsExpected.value()) {
          const auto *segmentHandle = segment.getSegment();
          if (!segmentHandle || !seenSegments.insert(segmentHandle).second)
            continue;
          segmentTable.push_back(segment);
        }
      }
    }
  }

  if (segmentTable.empty())
    return;

  for (auto &segment : segmentTable) {
    const auto *segmentHandle = segment.getSegment();
    if (!segmentHandle)
      continue;

    auto insertResult = SegmentMap.insert({segmentHandle, SegmentID});
    if (!insertResult.second)
      continue;
    SegmentID++;

    Segment segmentRecord{};
    segmentRecord.segment_name_id = getOrStoreStringID(segment.getName());
    segmentRecord.segment_type = segment.getType();
    segmentRecord.virtual_address = segment.getVirtualAddress();
    segmentRecord.physical_address = segment.getPhysicalAddress();
    segmentRecord.segment_offset = segment.getOffset();
    segmentRecord.segment_permissions = segment.getSegmentFlags();
    segmentRecord.segment_file_size = segment.getFileSize();
    segmentRecord.segment_memory_size = segment.getMemorySize();
    segmentRecord.segment_alignment = segment.getPageAlignment();
    segments.push_back(std::move(segmentRecord));
  }

  auto outputSectionsExpected = linker->getAllOutputSections();
  if (!outputSectionsExpected)
    return;

  auto recordSegmentOutputSection =
      [&](const plugin::Segment &segment,
          const plugin::OutputSection &outputSection) {
        const auto segmentIt = SegmentMap.find(segment.getSegment());
        if (segmentIt == SegmentMap.end())
          return;
        const auto outputSectionIt =
            OutputSectionMap.find(outputSection.getOutputSection());
        if (outputSectionIt == OutputSectionMap.end())
          return;

        const uint32_t segmentID = segmentIt->second;
        const uint32_t outputSectionID = outputSectionIt->second;
        if (segmentID < segments.size()) {
          auto &segmentOutputSectionIDs = segments[segmentID].output_section_id;
          if (std::find(segmentOutputSectionIDs.begin(),
                        segmentOutputSectionIDs.end(),
                        outputSectionID) == segmentOutputSectionIDs.end())
            segmentOutputSectionIDs.push_back(outputSectionID);
        }

        if (outputSectionID < sections.size()) {
          auto &sectionSegmentIDs = sections[outputSectionID].segment_id;
          if (std::find(sectionSegmentIDs.begin(), sectionSegmentIDs.end(),
                        segmentID) == sectionSegmentIDs.end())
            sectionSegmentIDs.push_back(segmentID);
        }
      };

  for (const auto &segment : segmentTable) {
    auto mappedOutputSectionsExpected = segment.getOutputSections(*linker);
    if (!mappedOutputSectionsExpected)
      continue;

    for (const auto &outputSection : mappedOutputSectionsExpected.value())
      recordSegmentOutputSection(segment, outputSection);
  }

  for (const auto &outputSection : outputSectionsExpected.value()) {
    auto mappedSegmentsExpected = outputSection.getSegments(*linker);
    if (!mappedSegmentsExpected)
      continue;

    for (const auto &segment : mappedSegmentsExpected.value())
      recordSegmentOutputSection(segment, outputSection);
  }
}

DMFXPlugin::ELFTypes DMFXPlugin::recordELFTypes(const MapHeader &header) {
  ELFTypes elfTypes{};
  addELFSectionTypes(elfTypes);
  if (hasArchitectureName(header.architecture_name, "hexagon")) {
    elfTypes.elf_section_types[0x70000003] = "SHT_HEXAGON_ATTRIBUTES";
  } else if (hasArchitectureName(header.architecture_name, "riscv")) {
    elfTypes.elf_section_types[0x70000003] = "SHT_RISCV_ATTRIBUTES";
  }
  addELFSegmentTypes(elfTypes);
  if (hasArchitectureName(header.architecture_name, "hexagon")) {
    elfTypes.elf_segment_types[0x70000003] = "PT_HEXAGON_ATTRIBUTES";
  } else if (hasArchitectureName(header.architecture_name, "riscv")) {
    elfTypes.elf_segment_types[0x70000003] = "PT_RISCV_ATTRIBUTES";
  }
  addELFSectionFlags(elfTypes);
  if (hasArchitectureName(header.architecture_name, "hexagon"))
    elfTypes.elf_section_flags[0x10000000] = "SHF_HEX_GPREL";
  addELFSegmentFlags(elfTypes);
  return elfTypes;
}

void DMFXPlugin::addELFSectionTypes(ELFTypes &elfTypes) {
  auto &map = elfTypes.elf_section_types;
  map[0] = "SHT_NULL";
  map[1] = "SHT_PROGBITS";
  map[2] = "SHT_SYMTAB";
  map[3] = "SHT_STRTAB";
  map[4] = "SHT_RELA";
  map[5] = "SHT_HASH";
  map[6] = "SHT_DYNAMIC";
  map[7] = "SHT_NOTE";
  map[8] = "SHT_NOBITS";
  map[9] = "SHT_REL";
  map[10] = "SHT_SHLIB";
  map[11] = "SHT_DYNSYM";
  map[12] = "SHT_NUM";
  map[0x70000000] = "SHT_LOPROC";
  map[0x7fffffff] = "SHT_HIPROC";
  map[0x80000000] = "SHT_LOUSER";
  map[0xffffffff] = "SHT_HIUSER";
}

void DMFXPlugin::addELFSegmentTypes(ELFTypes &elfTypes) {
  auto &map = elfTypes.elf_segment_types;
  map[0] = "PT_NULL";
  map[1] = "PT_LOAD";
  map[2] = "PT_DYNAMIC";
  map[3] = "PT_INTERP";
  map[4] = "PT_NOTE";
  map[5] = "PT_SHLIB";
  map[6] = "PT_PHDR";
  map[7] = "PT_TLS";
  map[8] = "PT_NUM";
  map[0x60000000] = "PT_LOOS";
  map[0x6474e550] = "PT_GNU_EH_FRAME";
  map[0x6474e551] = "PT_GNU_STACK";
  map[0x6474e552] = "PT_GNU_RELRO";
  map[0x6ffffffa] = "PT_LOSUNW";
  map[0x6ffffffa] = "PT_SUNWBSS";
  map[0x6ffffffb] = "PT_SUNWSTACK";
  map[0x6fffffff] = "PT_HISUNW";
  map[0x6fffffff] = "PT_HIOS";
  map[0x70000000] = "PT_LOPROC";
  map[0x7fffffff] = "PT_HIPROC";
}

void DMFXPlugin::addELFSectionFlags(ELFTypes &elfTypes) {
  auto &map = elfTypes.elf_section_flags;
  map[0x1] = "SHF_WRITE";
  map[0x2] = "SHF_ALLOC";
  map[0x4] = "SHF_EXECINSTR";
  map[0x00100000] = "SHF_RELA_LIVEPATCH";
  map[0x00200000] = "SHF_RO_AFTER_INIT";
  map[0xf0000000] = "SHF_MASKPROC";
}

void DMFXPlugin::addELFSegmentFlags(ELFTypes &elfTypes) {
  auto &map = elfTypes.elf_segment_flags;
  map[1 << 0] = "PF_X";
  map[1 << 1] = "PF_W";
  map[1 << 2] = "PF_R";
  map[0x0ff00000] = "PF_MASKOS";
  map[0xf0000000] = "PF_MASKPROC";
}

void DMFXPlugin::recordOutputSectionPadding(
    const eld::plugin::Padding &padding,
    const eld::plugin::OutputSection &section) {
  OutputSectionPadding pad{};

  const auto outputSectionIt =
      OutputSectionMap.find(section.getOutputSection());
  pad.output_section_id =
      outputSectionIt != OutputSectionMap.end() ? outputSectionIt->second : 0;
  pad.start_offset = padding.startOffset;
  pad.end_offset = padding.startOffset + padding.size;
  pad.fill_value = padding.fillValue;
  pad.is_alignment = padding.isAlignment;

  paddings.push_back(pad);
}

void DMFXPlugin::recordInputFileSentinel() {
  getOrStoreStringID("");
  InputTable inputFileRecord{};
  inputFileRecord.member_or_object_file_id = 0;
  inputFileRecord.archive_file_entry_id = 0;
  inputFileRecord.input_file_size = 0;
  inputFiles.push_back(inputFileRecord);
  InputFileID++;
}

void DMFXPlugin::recordInputFile(const eld::plugin::InputFile &inputFile) {
  if (!inputFile)
    return;

  uint32_t objectFileNameID = getOrStoreStringID(inputFile.getRealPath());
  uint32_t archiveFileNameID = 0;

  if (inputFile.isArchive()) {
    archiveFileNameID = getOrStoreStringID(inputFile.getRealPath());
    if (!VisitedArchives.count(archiveFileNameID)) {
      InputTable archiveSentinel{};
      archiveSentinel.member_or_object_file_id = 0;
      archiveSentinel.archive_file_entry_id = archiveFileNameID;
      inputFiles.push_back(archiveSentinel);
      VisitedArchives.insert({archiveFileNameID, InputFileID++});
    }

    if (inputFile.isArchiveMember())
      objectFileNameID = getOrStoreStringID(inputFile.getMemberName());
  }

  InputTable inputFileRecord{};
  InputFileMap.insert({inputFile.getInputFile(), InputFileID});
  inputFileRecord.member_or_object_file_id = objectFileNameID;
  inputFileRecord.archive_file_entry_id = archiveFileNameID;
  inputFileRecord.input_file_size = static_cast<uint64_t>(inputFile.getSize());
  inputFiles.push_back(inputFileRecord);
  InputFileID++;
}

void DMFXPlugin::recordInputSectionSentinel() {
  InputSection inputSection{};
  inputSection.input_section_id = 0;
  inputSections.push_back(inputSection);
  InputSectionID = 1;
}

void DMFXPlugin::recordInputSection(const InputSectionSnapshot &section) {
  if (!section.section)
    return;

  InputSection inputSection{};
  InputSectionMap.insert({section.section, InputSectionID++});

  inputSection.input_section_id = getOrStoreStringID(section.name);

  const auto outputSectionIt = OutputSectionMap.find(section.outputSection);
  inputSection.output_section_id =
      outputSectionIt != OutputSectionMap.end() ? outputSectionIt->second : 0;

  const bool hasValidSectionOffset =
      section.offset &&
      section.offset.value() != std::numeric_limits<uint64_t>::max();
  if (hasValidSectionOffset)
    inputSection.section_offset = section.offset.value();

  if (!section.isAlloc) {
    if (inputSection.output_section_id < sections.size()) {
      const uint64_t outputSectionOffset =
          sections[inputSection.output_section_id].output_section_offset;
      inputSection.virtual_address = outputSectionOffset;
      inputSection.physical_address = outputSectionOffset;
      if (hasValidSectionOffset) {
        inputSection.virtual_address += section.offset.value();
        inputSection.physical_address += section.offset.value();
      }
    }
  } else {
    if (inputSection.output_section_id < sections.size()) {
      inputSection.virtual_address =
          sections[inputSection.output_section_id].virtual_address;
      if (hasValidSectionOffset)
        inputSection.virtual_address += section.offset.value();
      inputSection.physical_address =
          sections[inputSection.output_section_id].physical_address;
      if (hasValidSectionOffset)
        inputSection.physical_address += section.offset.value();
    }
  }

  inputSection.section_size = section.size;

  const auto inputFileIt = InputFileMap.find(section.inputFile);
  inputSection.input_file_id =
      inputFileIt != InputFileMap.end() ? inputFileIt->second : 0;

  if (section.isNull)
    inputSection.elf_section_type = ELFSectionTypeNull;
  else if (section.isProgBits)
    inputSection.elf_section_type = ELFSectionTypeProgBits;
  else if (section.isNoBits)
    inputSection.elf_section_type = ELFSectionTypeNoBits;
  else if (section.isNote)
    inputSection.elf_section_type = ELFSectionTypeNote;

  if (section.isWritable)
    inputSection.elf_section_flag |= ELFSectionFlagWrite;
  if (section.isAlloc)
    inputSection.elf_section_flag |= ELFSectionFlagAlloc;
  if (section.isCode)
    inputSection.elf_section_flag |= ELFSectionFlagExecInstr;

  inputSection.section_alignment = section.alignment;
  inputSection.discarded_kind = DiscardedKindNone;
  if (section.isGarbageCollected)
    inputSection.discarded_kind = DiscardedKindGarbageCollected;
  else if (section.isDiscarded)
    inputSection.discarded_kind = DiscardedKindDiscarded;

  inputSection.section_origin_kind = SectionOriginDefault;

  inputSection.entry_size = section.entrySize;

  inputSection.link_index = 0;
  inputSection.section_info = 0;
  if (section.rule) {
    const auto ruleIt = RuleMap.find(section.rule);
    if (ruleIt != RuleMap.end())
      inputSection.linker_script_rule_id = ruleIt->second;
    else
      inputSection.linker_script_rule_id =
          recordRule(plugin::LinkerScriptRule{section.rule},
                     inputSection.output_section_id);
  }

  inputSections.push_back(inputSection);
}

void DMFXPlugin::recordFragmentSentinel() {
  Fragment fragment{};
  fragment.fragment_type = 0;
  fragment.fragment_owning_section_id = 0;
  fragmentRecords.push_back(fragment);
}

void DMFXPlugin::recordFragment(const FragmentSnapshot &fragmentSnapshot) {
  if (!fragmentSnapshot.section)
    return;

  Fragment fragment{};
  fragment.fragment_type = FragmentTypeRegular;
  fragment.fragment_size = fragmentSnapshot.size;

  const auto inputSectionIt = InputSectionMap.find(fragmentSnapshot.section);
  fragment.fragment_owning_section_id =
      inputSectionIt != InputSectionMap.end() ? inputSectionIt->second : 0;

  fragmentRecords.push_back(fragment);
}

void DMFXPlugin::recordSymbolSentinel() {
  Symbol symbol{};
  symbol.symbol_name_id = 0;
  symbol.symbol_size = 0;
  symbol.symbol_value = 0;
  symbolRecords.push_back(symbol);

  CommonSymbol commonSymbol{};
  commonSymbol.common_symbol_id = 0;
  commonSymbolRecords.push_back(commonSymbol);
}

void DMFXPlugin::recordSymbol(const eld::plugin::Symbol &symbol) {
  if (!symbol)
    return;

  const uint64_t symbolID = symbolRecords.size();
  if (!SymbolMap.insert({symbol.getSymbol(), symbolID}).second)
    return;

  Symbol symbolRecord{};
  symbolRecord.symbol_name_id = getOrStoreStringID(symbol.getName());
  symbolRecord.symbol_value = symbol.getValue();
  symbolRecord.symbol_size = symbol.getSize();
  symbolRecord.symbol_binding = getSymbolBinding(symbol);

  const auto inputSection = symbol.getChunk().getSection();
  const auto inputSectionIt = InputSectionMap.find(inputSection.getSection());
  symbolRecord.input_section_id =
      inputSectionIt != InputSectionMap.end() ? inputSectionIt->second : 0;

  const auto inputFile = inputSection.getInputFile();
  const auto inputFileIt = InputFileMap.find(inputFile.getInputFile());
  symbolRecord.input_file_id =
      inputFileIt != InputFileMap.end() ? inputFileIt->second : 0;

  if (symbol.isCommon()) {
    auto sourceSymbol = symbol;
    const auto sourceInputFile = sourceSymbol.getInputFile();
    const auto sourceInputFileIt =
        InputFileMap.find(sourceInputFile.getInputFile());
    if (sourceInputFileIt != InputFileMap.end())
      symbolRecord.input_file_id = sourceInputFileIt->second;
  }

  symbolRecord.is_no_type = symbol.isNoType();
  symbolRecord.is_object_type = symbol.isObject();
  symbolRecord.is_function_type = symbol.isFunction();
  symbolRecord.is_section_type = symbol.isSection();
  symbolRecord.is_file_type = symbol.isFile();
  symbolRecord.is_common = symbol.isCommon();

  symbolRecords.push_back(symbolRecord);

  if (symbolRecord.is_common)
    recordCommonSymbol(symbol, symbolID);
}

void DMFXPlugin::recordCommonSymbol(const eld::plugin::Symbol &symbol,
                                    uint64_t resolvedSymbolID) {
  CommonSymbol commonSymbolRecord{};
  commonSymbolRecord.common_symbol_id = commonSymbolRecords.size();
  commonSymbolRecord.symbol_size = symbol.getSize();

  const auto symbolRecord = symbolRecords[resolvedSymbolID];
  commonSymbolRecord.input_file_id = symbolRecord.input_file_id;
  commonSymbolRecord.resolved_symbol_id = resolvedSymbolID;
  commonSymbolRecord.is_garbage_collected = symbol.isGarbageCollected();

  if (symbolRecord.input_section_id < inputSections.size())
    commonSymbolRecord.output_section_id =
        inputSections[symbolRecord.input_section_id].output_section_id;
  if (commonSymbolRecord.output_section_id == 0) {
    const auto outputSection =
        symbol.getChunk().getSection().getOutputSection();
    const auto outputSectionIt =
        OutputSectionMap.find(outputSection.getOutputSection());
    if (outputSectionIt != OutputSectionMap.end())
      commonSymbolRecord.output_section_id = outputSectionIt->second;
  }

  commonSymbolRecords.push_back(commonSymbolRecord);
}

void DMFXPlugin::recordInputFilesSectionsAndFragments() {
  for (const auto &inputFile : inputFileHandles)
    recordInputFile(inputFile);

  for (const auto &section : inputSectionsSnapshot)
    recordInputSection(section);

  for (const auto &fragment : fragments)
    recordFragment(fragment);
}

void DMFXPlugin::recordSymbols() {
  auto symbolsExpected = linker->getAllSymbols();
  if (!symbolsExpected)
    return;

  std::vector<plugin::Symbol> symbols = std::move(symbolsExpected.value());
  for (auto &symbol : symbols)
    recordSymbol(symbol);
}

void DMFXPlugin::recordTrampolines() {
  auto outputSectionsExpected = linker->getAllOutputSections();
  if (!outputSectionsExpected)
    return;

  for (const auto &outputSection : outputSectionsExpected.value()) {
    const auto outputSectionIt =
        OutputSectionMap.find(outputSection.getOutputSection());
    if (outputSectionIt == OutputSectionMap.end())
      continue;

    for (const auto &stub : outputSection.getStubs()) {
      const auto stubSymbol = stub.getStubSymbol();
      const auto targetSymbol = stub.getTargetSymbol();
      recordSymbol(stubSymbol);
      recordSymbol(targetSymbol);
      const auto stubSymbolIt = SymbolMap.find(stubSymbol.getSymbol());
      const auto targetSymbolIt = SymbolMap.find(targetSymbol.getSymbol());
      if (stubSymbolIt == SymbolMap.end() || targetSymbolIt == SymbolMap.end())
        continue;

      Trampoline trampoline{};
      trampoline.trampoline_symbol_id = stubSymbolIt->second;
      trampoline.target_symbol_id = targetSymbolIt->second;
      trampoline.output_section_id = outputSectionIt->second;
      trampolineRecords.push_back(trampoline);
    }
  }
}

bool DMFXPlugin::save(MaxSizes ms, const MapFile &mf) {
  std::vector<uint8_t> buffer;

  // Use the quickSerialization overload that accepts an explicit context.
  auto written = bitsery::quickSerialization(
      ms, bitsery::OutputBufferAdapter<std::vector<uint8_t>>(buffer), mf);
  std::string outputName = linker->getOutputFileName();
  constexpr std::string_view elfExtension = ".elf";
  constexpr std::string_view mapBinExtension = ".map.bin";
  if (outputName.size() >= elfExtension.size() &&
      outputName.compare(outputName.size() - elfExtension.size(),
                         elfExtension.size(), elfExtension) == 0)
    outputName.replace(outputName.size() - elfExtension.size(),
                       elfExtension.size(), mapBinExtension);
  else
    outputName.append(mapBinExtension);
  std::ofstream outfile(outputName, std::ios::binary);
  if (!outfile) {
    linker->reportDiag(
        linker->getErrorDiagID(
            "DMFX[PluginMapWriteOpenFailed] Failed to open binary map file "
            "for writing. | path=%0"),
        outputName);
    return false;
  }
  outfile.write(reinterpret_cast<const char *>(buffer.data()), written);
  if (!outfile) {
    linker->reportDiag(
        linker->getErrorDiagID(
            "DMFX[PluginMapWriteFailed] Failed to write binary map file. | "
            "path=%0"),
        outputName);
    return false;
  }
  outfile.close();
  if (!outfile) {
    linker->reportDiag(
        linker->getErrorDiagID(
            "DMFX[PluginMapWriteFailed] Failed to write binary map file. | "
            "path=%0"),
        outputName);
    return false;
  }
  std::cout << "Binary map file written: " << written << " bytes." << std::endl;
  return true;
}

ELD_REGISTER_PLUGIN(DMFXPlugin)
