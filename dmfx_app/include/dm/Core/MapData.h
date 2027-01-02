//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CORE_MAPDATA_H
#define DM_CORE_MAPDATA_H

#include "bitsery/adapter/stream.h"
#include "bitsery/traits/string.h"
#include "bitsery/traits/vector.h"
#include <bitsery/adapter/buffer.h>
#include <bitsery/bitsery.h>
#include <dm/Core/LLVMELFReader.h>
#include <dm/Support/DirectoryUtil.h>
#include <dmfx_schema/DMFXBinarySchema.h>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <bitsery/adapter/buffer.h>
#include <bitsery/bitsery.h>

#include <bitsery/ext/std_map.h>
#include <bitsery/ext/std_optional.h>
#include <bitsery/traits/string.h>
#include <bitsery/traits/vector.h>

#include <cstdint>
#include <map>
#include <memory>

namespace DMFX {

struct MapDataTypes {
public:
  typedef uint64_t OutputSectionIDType;
  typedef uint64_t SymbolIDType;
  typedef uint64_t SymbolNameIDType;
  typedef uint32_t ScriptFileIDType;
  typedef uint32_t LinkerScriptIDType;
  typedef uint32_t RuleIDType;
  typedef uint32_t ExpressionIDType;
  typedef uint64_t FragmentIDType;
  typedef uint64_t InputSectionIDType;
  typedef uint64_t PaddingIDType;
  typedef uint32_t InputTableIDType;
  typedef uint32_t WildcardPatternNameIDType;
  typedef uint32_t ArchiveMemberNameIDType;
  typedef uint32_t ArchiveFileNameIDType;
  typedef uint32_t ObjectFileNameIDType;
  typedef uint32_t OutputSectionNameIDType;
  typedef uint32_t InputSectionNameIDType;
  typedef uint32_t SegmentIDType;
  typedef uint32_t SegmentNameIDType;
  typedef uint64_t ResolvedSymbolIDType;
  typedef uint64_t CommonSymbolIDType;
  typedef uint64_t TrampolineIDType;
  typedef uint64_t CREFIDType;
  typedef uint64_t SymbolInfoType;
};

class MapConfig;
class DMFXInfo;

class MapData {

public:
  MapData(const MapConfig *Config);
  ~MapData();

  // Bitsery binary map schema. These aliases are the app-facing names for the
  // shared schema used by the plugin writer and app reader.
  using MaxSizes = BinarySchema::MaxSizes;
  using MapHeader = BinarySchema::MapHeader;
  using Segment = BinarySchema::Segment;
  using ELFTypes = BinarySchema::ELFTypes;
  using Rule = BinarySchema::Rule;
  using OutputSection = BinarySchema::OutputSection;
  using MemoryRegion = BinarySchema::MemoryRegion;
  using OutputSectionPadding = BinarySchema::OutputSectionPadding;
  using Padding = BinarySchema::OutputSectionPadding;
  using InputTable = BinarySchema::InputTable;
  using InputSection = BinarySchema::InputSection;
  using Fragment = BinarySchema::Fragment;
  using Symbol = BinarySchema::Symbol;
  using CommonSymbol = BinarySchema::CommonSymbol;
  using Trampoline = BinarySchema::Trampoline;
  using LinkerScriptFile = BinarySchema::LinkerScriptFile;
  using MapFile = BinarySchema::MapFile;

  struct OutputSectionELFInfo {
    std::string name;
    uint64_t index;
    uint64_t virtual_address;
    uint64_t output_section_offset;
    uint64_t output_section_size;
    uint64_t output_section_permissions;
    uint64_t output_section_alignment;
    uint64_t entry_size;
    uint32_t output_section_type;
    uint64_t link_index;
    uint64_t section_info;
  };

  struct SymbolELFInfo {
    uint64_t index;
    std::string name;
    uint64_t value;
    uint64_t size;
    std::string binding_name;
    uint32_t binding;
    std::string type_name;
    uint32_t type;
    uint64_t other;
    std::string section_name;
    uint64_t section_index;
  };

  struct ProgramHeaderELFInfo {
    uint64_t index;
    std::string type_name;
    uint32_t type;
    uint64_t offset;
    uint64_t virtual_address;
    uint64_t physical_address;
    uint64_t file_size;
    uint64_t memory_size;
    uint32_t flags;
    uint64_t alignment;
  };

  struct ELFSymbolFilter {
    bool match_section_index = false;
    uint64_t section_index = 0;
    bool match_section_name = false;
    std::string section_name;
    bool match_binding = false;
    uint32_t binding = 0;
    bool match_type = false;
    uint32_t type = 0;
  };

  // Filter Descriptor. This is to be used by all DMFX Windows that implement
  // a content filter. Filter strategy.
  typedef enum { String = 0x1, Wildcard = 0x2 } FilterStrategy;

  // Filter payload.
  typedef struct {
    std::string name;
    FilterStrategy strategy;
  } FilterDesc;

  typedef enum SectionType : uint8_t {
    Code,
    Data,
    ReadOnly,
    Debug,
    BSS,
    Ignore,
    NoAlloc,
  } SectionType;

  using OutputSectionSizeTotals = std::map<SectionType, uint64_t>;

  enum class SymbolDiffKind : uint8_t {
    Added,
    Removed,
    Modified,
  };

  struct OutputSectionSymbolDiffSymbol {
    SymbolDiffKind kind = SymbolDiffKind::Modified;
    std::string symbol_name;
    std::string archive_name;
    std::string object_name;
    std::string symbol_type;
    bool has_old_symbol = false;
    bool has_new_symbol = false;
    uint64_t old_symbol_value = 0;
    uint64_t new_symbol_value = 0;
    uint64_t old_symbol_size = 0;
    uint64_t new_symbol_size = 0;
    std::string old_output_section_name;
    std::string new_output_section_name;
  };

  struct OutputSectionSymbolDiff {
    std::string section_name;
    bool has_old_section = false;
    bool has_new_section = false;
    uint64_t old_section_size = 0;
    uint64_t new_section_size = 0;
    std::vector<OutputSectionSymbolDiffSymbol> added_symbols;
    std::vector<OutputSectionSymbolDiffSymbol> removed_symbols;
    std::vector<OutputSectionSymbolDiffSymbol> modified_symbols;
  };

  bool loadMap(std::string map);

  static std::vector<OutputSectionSymbolDiff>
  buildOutputSectionSymbolDiff(const MapData *oldMapData,
                               const MapData *newMapData);

  std::string getELFTypeString(uint32_t type) const;

  std::string getFlagString(uint32_t flag) const;

  std::string getELFSegmentTypeString(uint32_t type) const;

  std::string getElfSegmentFlagString(uint32_t flag) const;

  SectionType getSectionType(const OutputSection &section) const;

  SectionType getSectionType(const InputSection &section) const;

  SectionType getSectionType(const OutputSectionELFInfo &section) const;

  std::string getSectionTypeString(SectionType type) const;

  OutputSectionSizeTotals getOutputSectionSizeTotalsByType() const;

  bool hasOutputSections() const;

  // Human-readable build identifier for window titles.
  std::string getBuildString(const std::string &mapFileName) const;

  int readBinaryMap();
  const MapFile &getMapFile() const;
  // Files that supplied the loaded data, including fallback and companion files
  // found next to the configured inputs.
  const std::vector<std::string> &getLoadedFiles() const;

  // Lazily deserialized binary map accessors.
  const std::vector<const OutputSection *> &getOutputSectionVector() const;
  const std::vector<Segment> &getSegmentVector() const;
  const std::vector<MemoryRegion> &getMemoryRegionVector() const;
  const std::vector<Padding> &getOutputSectionPaddingVector() const;
  const std::vector<InputTable> &getInputTableVector() const;
  const std::vector<InputSection> &getInputSectionVector() const;
  // Shared presentation checks; raw records and their IDs remain unchanged.
  static bool isDiscardedInputSection(const InputSection &section);
  // Includes GC common symbols even when they have no owning input section.
  bool isDiscardedSymbol(uint64_t symbolID) const;
  const std::vector<Rule> &getRuleVector() const;
  // Lazy indexes belong to the loading/UI thread; prepare before snapshotting.
  // Do not access this MapData concurrently while loading or building caches.
  const std::vector<uint64_t> &getInputSectionIDsForRule(uint64_t id) const;
  const std::vector<uint64_t> &getSymbolIDsForInputSection(uint64_t id) const;
  const Rule *getRuleFromID(MapDataTypes::RuleIDType id) const;
  const std::vector<Fragment> &getFragmentVector() const;
  const std::vector<Symbol> &getResolvedSymbolVector() const;
  const std::vector<CommonSymbol> &getCommonSymbolVector() const;
  const std::vector<LinkerScriptFile> &getLinkerScriptFileVector() const;
  const std::vector<const OutputSection *> &
  getInputAnalysisOutputSectionVector() const;
  const std::vector<InputSection> &getInputAnalysisInputSectionVector() const;
  const std::vector<Symbol> &getInputAnalysisResolvedSymbolVector() const;
  std::vector<MapDataTypes::InputTableIDType> getInputAnalysisInputIDsForInput(
      MapDataTypes::InputTableIDType inputID) const;
  std::vector<MapDataTypes::InputTableIDType> getInputAnalysisInputIDsForInputs(
      const std::vector<MapDataTypes::InputTableIDType> &inputIDs) const;
  std::vector<InputSection> getInputAnalysisInputSectionsForInput(
      MapDataTypes::InputTableIDType inputID) const;
  std::vector<InputSection> getInputAnalysisInputSectionsForInputs(
      const std::vector<MapDataTypes::InputTableIDType> &inputIDs) const;
  std::vector<Symbol> getInputAnalysisResolvedSymbolsForInput(
      MapDataTypes::InputTableIDType inputID) const;
  std::vector<Symbol> getInputAnalysisResolvedSymbolsForInputs(
      const std::vector<MapDataTypes::InputTableIDType> &inputIDs) const;
  std::vector<const OutputSection *> getInputAnalysisOutputSectionsForInput(
      MapDataTypes::InputTableIDType inputID) const;
  std::vector<const OutputSection *> getInputAnalysisOutputSectionsForInputs(
      const std::vector<MapDataTypes::InputTableIDType> &inputIDs) const;
  const std::vector<OutputSectionELFInfo> &getELFOutputSectionInfo() const;
  const std::vector<SymbolELFInfo> &getELFSymbolInfo() const;
  const std::vector<ProgramHeaderELFInfo> &getELFProgramHeaderInfo() const;
  std::vector<const SymbolELFInfo *>
  getELFSymbols(const ELFSymbolFilter &filter) const;
  std::vector<const SymbolELFInfo *>
  getELFSymbolsForSectionIndex(uint64_t sectionIndex) const;
  std::vector<const SymbolELFInfo *>
  getELFSymbolsForSectionName(const std::string &sectionName) const;
  std::vector<const SymbolELFInfo *>
  getELFSymbolsForOutputSectionName(const std::string &outputSectionName) const;
  std::vector<const SymbolELFInfo *>
  getELFSymbolsForBinding(uint32_t binding) const;
  std::vector<const SymbolELFInfo *> getELFSymbolsForType(uint32_t type) const;
  std::string getStringFromId(uint32_t id) const;
  const OutputSection *
  getOutputSectionFromID(MapDataTypes::OutputSectionIDType id) const;
  std::string getOutputSectionName(const OutputSection &section) const;
  std::string
  getOutputSectionNameFromID(MapDataTypes::OutputSectionIDType id) const;
  const InputSection *
  getInputSectionFromID(MapDataTypes::InputSectionIDType id) const;
  std::string getInputSectionName(const InputSection &section) const;
  std::string
  getInputSectionNameFromID(MapDataTypes::InputSectionIDType id) const;
  const InputTable *getInputFileFromID(MapDataTypes::InputTableIDType id) const;
  std::string getInputFileName(const InputTable &inputFile) const;
  std::string getArchiveName(const InputTable &inputFile) const;
  std::string getInputFileNameFromID(MapDataTypes::InputTableIDType id) const;
  std::string
  getArchiveNameFromInputFileID(MapDataTypes::InputTableIDType id) const;
  std::string getSymbolTypeString(const Symbol &symbol) const;
  std::string getSymbolBindingString(const Symbol &symbol) const;
  const Padding *getPaddingFromID(MapDataTypes::PaddingIDType id) const;
  const Segment *getSegmentFromID(MapDataTypes::SegmentIDType id) const;
  std::string getSegmentName(const Segment &segment) const;
  std::string getSegmentNameFromID(MapDataTypes::SegmentIDType id) const;
  const Symbol *getSymbolFromID(MapDataTypes::ResolvedSymbolIDType id) const;
  std::string getSymbolName(const Symbol &symbol) const;
  std::string getSymbolNameFromID(MapDataTypes::ResolvedSymbolIDType id) const;
  const CommonSymbol *
  getCommonSymbolFromID(MapDataTypes::CommonSymbolIDType id) const;

private:
  bool ensureBinaryMapLoaded() const;
  bool readBinaryMapFromFile(const std::string &filename) const;
  bool populateFromELF(const std::string &filename) const;
  bool populateFromArchive(const std::string &filename) const;
  void populateMissingOutputSectionFieldsFromELF() const;
  void populateSegmentOutputSectionMappingFromELF() const;
  void populateBinaryMapFromELFData() const;
  void rebuildOutputSectionPointers() const;
  void rebuildInputAnalysisData() const;
  void rebuildRelationshipIndexes() const;
  bool isDebugOutputSection(const OutputSection &section) const;
  bool isDebugInputSection(const InputSection &section) const;
  bool isDebugSymbol(const Symbol &symbol) const;
  void clearBinaryMapData() const;
  void clearELFData() const;

  const MapConfig *Config = nullptr;
  DMFX::DMFXInfo *DMFXInfo = nullptr;
  bool isGood = false;

  // Binary map cache (bitsery deserialized).
  mutable bool BinaryMapLoaded = false;
  mutable bool BinaryMapLoadSucceeded = false;
  mutable MapFile MapFileData{};
  mutable bool RelationshipIndexesBuilt = false;
  mutable std::unordered_map<uint64_t, std::vector<uint64_t>>
      InputSectionsByRule;
  mutable std::unordered_map<uint64_t, std::vector<uint64_t>>
      SymbolsByInputSection;
  mutable std::vector<const OutputSection *> OutputSectionPtrs{};
  mutable std::unordered_set<uint64_t> DiscardedCommonSymbolIDs{};
  mutable bool InputAnalysisDataBuilt = false;
  mutable std::vector<const OutputSection *> InputAnalysisOutputSectionPtrs{};
  mutable std::vector<InputSection> InputAnalysisInputSections{};
  mutable std::vector<Symbol> InputAnalysisResolvedSymbols{};
  mutable std::vector<OutputSectionELFInfo> ELFOutputSectionInfo{};
  mutable std::vector<SymbolELFInfo> ELFSymbolInfo{};
  mutable std::vector<ProgramHeaderELFInfo> ELFProgramHeaderInfo{};
  mutable ELFFileType FileType = ELFFileType::Unknown;
  mutable std::string ELFInputFileName{};
  mutable std::vector<std::string> LoadedFiles{};
};

// Convenience aliases for the bitsery structs. Older code in Widgets expects
// these names to exist directly under the DMFX namespace.
using OutputSection = MapData::OutputSection;
using Segment = MapData::Segment;
using InputSection = MapData::InputSection;
using OutputSectionPadding = MapData::Padding;
using Padding = MapData::Padding;
using InputTable = MapData::InputTable;
using Fragment = MapData::Fragment;
using Symbol = MapData::Symbol;
using CommonSymbol = MapData::CommonSymbol;

} // Namespace DMFX

#endif // DM_CORE_MAPDATA_H
