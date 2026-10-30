//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef ELD_PLUGIN_DMFX_PLUGIN_H
#define ELD_PLUGIN_DMFX_PLUGIN_H

#include "Defines.h"
#include "LayoutWrapper.h"
#include "LinkerPlugin.h"
#include "PluginADT.h"
#include "bitsery/adapter/stream.h"
#include "bitsery/traits/string.h"
#include "bitsery/traits/vector.h"
#include <bitsery/adapter/buffer.h>
#include <bitsery/bitsery.h>
#include <dmfx_schema/DMFXBinarySchema.h>

#include <bitsery/ext/std_map.h>
#include <bitsery/ext/std_optional.h>
#include <bitsery/traits/string.h>
#include <bitsery/traits/vector.h>

#include <algorithm>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace eld {
namespace plugin {
namespace Script {
struct ScriptCommand;
} // namespace Script
struct Chunk;
struct InputFile;
class LinkerWrapper;
struct OutputSection;
struct Padding;
struct Section;
struct Symbol;
} // namespace plugin
} // namespace eld

using namespace eld;
using namespace eld::plugin;

class DMFXPlugin : public eld::plugin::LinkerPlugin {
public:
  DMFXPlugin();

  void Init(const std::string &options) override;
  void ActBeforeSectionMerging() override;
  void ActBeforePerformingLayout() override;
  void ActBeforeWritingOutput() override;

  // Bitsery binary map schema. Keep these aliases for existing plugin and
  // Python binding users while sharing one serialization definition with the
  // app reader.
  using MaxSizes = DMFX::BinarySchema::MaxSizes;
  using MapHeader = DMFX::BinarySchema::MapHeader;
  using Segment = DMFX::BinarySchema::Segment;
  using ELFTypes = DMFX::BinarySchema::ELFTypes;
  using Rule = DMFX::BinarySchema::Rule;
  using OutputSection = DMFX::BinarySchema::OutputSection;
  using MemoryRegion = DMFX::BinarySchema::MemoryRegion;
  using OutputSectionPadding = DMFX::BinarySchema::OutputSectionPadding;
  using InputTable = DMFX::BinarySchema::InputTable;
  using InputSection = DMFX::BinarySchema::InputSection;
  using Fragment = DMFX::BinarySchema::Fragment;
  using Symbol = DMFX::BinarySchema::Symbol;
  using CommonSymbol = DMFX::BinarySchema::CommonSymbol;
  using Trampoline = DMFX::BinarySchema::Trampoline;
  using LinkerScriptFile = DMFX::BinarySchema::LinkerScriptFile;
  using MapFile = DMFX::BinarySchema::MapFile;

private:
  struct InputSectionSnapshot {
    eld::Section *section = nullptr;
    eld::InputFile *inputFile = nullptr;
    const eld::OutputSectionEntry *outputSection = nullptr;
    eld::RuleContainer *rule = nullptr;
    std::string name;
    std::optional<uint64_t> offset;
    uint32_t size = 0;
    uint32_t alignment = 0;
    uint32_t entrySize = 0;
    bool isNull = false;
    bool isProgBits = false;
    bool isNoBits = false;
    bool isNote = false;
    bool isWritable = false;
    bool isAlloc = false;
    bool isCode = false;
    bool isGarbageCollected = false;
    bool isDiscarded = false;
  };

  struct FragmentSnapshot {
    eld::Section *section = nullptr;
    uint32_t size = 0;
  };

  /// Records map data
  void recordBinaryMap();

  /// Records map file header info.
  MapHeader recordHeader();

  /// Records sentinel string table entry.
  void recordStringsSentinel();

  uint32_t getOrStoreStringID(const std::string &name);

  /// Records sentinel output section entry.
  void recordOutputSectionSentinel();

  /// Records output section info.
  void recordOutputSection();

  bool recordMemoryRegions();

  /// Records linker script rule information.
  uint32_t recordRule(const eld::plugin::LinkerScriptRule &rule,
                      uint64_t outputSectionID);

  /// Records the root linker script and files referenced by INCLUDE commands.
  void recordLinkerScriptFiles();

  void recordLinkerScriptCommands(
      const std::vector<eld::plugin::Script::ScriptCommand *> &commands);

  void recordLinkerScriptFile(const std::string &filePath, bool isFound = true);

  /// Records ELF segment info and section-to-segment mappings.
  void recordSegments();

  /// Records ELF section/segment type and flag lookup tables.
  ELFTypes recordELFTypes(const MapHeader &header);

  /// Records ELF section type lookup table.
  void addELFSectionTypes(ELFTypes &elfTypes);

  /// Records ELF segment type lookup table.
  void addELFSegmentTypes(ELFTypes &elfTypes);

  /// Records ELF section flag lookup table.
  void addELFSectionFlags(ELFTypes &elfTypes);

  /// Records ELF segment flag lookup table.
  void addELFSegmentFlags(ELFTypes &elfTypes);

  /// Records output section padding info.
  void recordOutputSectionPadding(const eld::plugin::Padding &padding,
                                  const eld::plugin::OutputSection &section);

  /// Records sentinel input file entry.
  void recordInputFileSentinel();

  /// Records input file entries.
  void recordInputFile(const eld::plugin::InputFile &inputFile);

  /// Records sentinel input section entry.
  void recordInputSectionSentinel();

  /// Records input section entries.
  void recordInputSection(const InputSectionSnapshot &section);

  /// Records sentinel fragment entry.
  void recordFragmentSentinel();

  /// Records fragment entries.
  void recordFragment(const FragmentSnapshot &fragment);

  /// Records sentinel symbol entry.
  void recordSymbolSentinel();

  /// Records symbol entries.
  void recordSymbol(const eld::plugin::Symbol &symbol);

  /// Records common symbol entries.
  void recordCommonSymbol(const eld::plugin::Symbol &symbol,
                          uint64_t resolvedSymbolID);

  /// Records input files, input sections and fragments.
  void recordInputFilesSectionsAndFragments();

  /// Records resolved symbols.
  void recordSymbols();

  /// Records linker-generated trampolines.
  void recordTrampolines();

  /// Saves map file in binary format.
  bool save(MaxSizes ms, const MapFile &mf);

private:
  std::unique_ptr<eld::plugin::LayoutWrapper> Layout;
  eld::plugin::LinkerWrapper *linker;
  bool UseDMFX = false;
  std::string MapFileName;
  uint32_t StringID = 0;
  std::unordered_map<std::string, uint32_t> StringMap;
  std::vector<std::string> strings;
  uint32_t OutputSectionID = 0;
  uint32_t SegmentID = 0;
  uint64_t InputSectionID = 0;
  uint32_t InputFileID = 0;
  std::unordered_map<const void *, uint32_t> OutputSectionMap;
  std::unordered_map<const void *, uint32_t> MemoryRegionMap;
  std::unordered_map<const void *, uint32_t> SegmentMap;
  std::unordered_map<const void *, uint32_t> RuleMap;
  std::unordered_map<const void *, uint64_t> InputSectionMap;
  std::unordered_map<const void *, uint32_t> InputFileMap;
  std::unordered_map<const void *, uint64_t> SymbolMap;
  std::unordered_map<uint32_t, uint32_t> VisitedArchives;
  std::vector<DMFXPlugin::OutputSection> sections;
  std::vector<DMFXPlugin::MemoryRegion> memoryRegions;
  std::vector<DMFXPlugin::Rule> rules;
  std::vector<std::string> ruleStrings;
  std::vector<DMFXPlugin::Segment> segments;
  std::vector<DMFXPlugin::OutputSectionPadding> paddings;
  std::vector<DMFXPlugin::InputTable> inputFiles;
  std::vector<DMFXPlugin::InputSection> inputSections;
  std::vector<DMFXPlugin::Fragment> fragmentRecords;
  std::vector<DMFXPlugin::Symbol> symbolRecords;
  std::vector<DMFXPlugin::CommonSymbol> commonSymbolRecords;
  std::vector<DMFXPlugin::Trampoline> trampolineRecords;
  std::vector<DMFXPlugin::LinkerScriptFile> linkerScriptFiles;
  std::vector<eld::plugin::InputFile> inputFileHandles;
  std::vector<InputSectionSnapshot> inputSectionsSnapshot;
  std::vector<FragmentSnapshot> fragments;
  std::unordered_map<std::string, uint32_t> LinkerScriptFileMap;
};

#endif // ELD_PLUGIN_DMFX_PLUGIN_H
