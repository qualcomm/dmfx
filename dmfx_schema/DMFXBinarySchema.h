// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef DMFX_SCHEMA_DMFXBINARYSCHEMA_H
#define DMFX_SCHEMA_DMFXBINARYSCHEMA_H

#include <bitsery/ext/std_map.h>
#include <bitsery/traits/string.h>
#include <bitsery/traits/vector.h>

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace DMFX {
namespace BinarySchema {

inline constexpr int DefaultStringSize = 2048;
inline constexpr int LinkerScriptContentsSize = 1024 * 1024;
// ----------------------
// Context and helpers
// ----------------------

/**
 * Limits used during serialization/deserialization to prevent unbounded
 * reads/writes. Bitsery "context" is passed via the adapter and can be
 * accessed from any helper.
 */
struct MaxSizes {
  int string_size;      // Max characters allowed for strings
  uint32_t vector_size; // Max elements allowed for vectors/maps
};

/** Serialize/deserialize a string with a max length (from adapter context).
 */
template <typename S>
static inline void serializeStringWithMaxLength(S &s, std::string &value) {
  auto &limits = s.template context<MaxSizes>();
  s.text1b(value, static_cast<std::size_t>(limits.string_size));
}

/** Serialize/deserialize a vector of arithmetic/POD types with a max element
 * count. */
template <typename S, typename T>
static inline void serializeVectorWithMaxElements(S &s, std::vector<T> &vec) {
  auto &limits = s.template context<MaxSizes>();
  // Use the value<VSIZE> container overload so fundamental types don't need
  // a custom serialize() method.
  s.template container<sizeof(T)>(vec,
                                  static_cast<std::size_t>(limits.vector_size));
}

/** Serialize/deserialize a string vector with a max element count. */
template <typename S, typename T>
static inline void serializeStringVectorWithMaxElements(S &s,
                                                        std::vector<T> &vec) {
  auto &limits = s.template context<MaxSizes>();
  // For each string element, serialize it with a max size constraint from
  // context
  s.container(vec, static_cast<std::size_t>(limits.vector_size),
              [&limits](S &s, std::string &str) {
                s.text1b(str, static_cast<std::size_t>(limits.string_size));
              });
  // s.container(vec, static_cast<std::size_t>(limits.vector_size),
  //             [](S& s, T& element) { s.text1b(str, limits.vector_size); });
}

/** Serialize/deserialize a vector of objects with a max element count. */
template <typename S, typename T>
static inline void serializeObjectVectorWithMaxElements(S &s,
                                                        std::vector<T> &vec) {
  auto &limits = s.template context<MaxSizes>();
  s.container(vec, static_cast<std::size_t>(limits.vector_size),
              [](S &s, T &element) { s.object(element); });
}

/** Serialize/deserialize a std::map with explicit key/value serializers and a
 * max element count. */
template <typename S, typename K, typename V, typename KeySer, typename ValSer>
static inline void serializeMapWithMaxElements(S &s, std::map<K, V> &mapValue,
                                               KeySer serializeKey,
                                               ValSer serializeValue) {
  auto &limits = s.template context<MaxSizes>();
  s.ext(mapValue,
        bitsery::ext::StdMap{static_cast<std::size_t>(limits.vector_size)},
        [&](S &s, K &k, V &v) {
          serializeKey(s, k);
          serializeValue(s, v);
        });
}

/** Readability wrappers for fixed-width serialization. */
template <typename S> static inline void serializeUInt64(S &s, uint64_t &v) {
  s.value8b(v);
}
template <typename S> static inline void serializeUInt32(S &s, uint32_t &v) {
  s.value4b(v);
}
template <typename S> static inline void serializeUInt8(S &s, uint8_t &v) {
  s.value1b(v);
}
template <typename S>
static inline void
serializeELFTypeMapWithMaxElements(S &s,
                                   std::map<uint64_t, std::string> &mapValue) {
  auto &limits = s.template context<MaxSizes>();
  s.ext(mapValue,
        bitsery::ext::StdMap{static_cast<std::size_t>(limits.vector_size)},
        [&](S &s, uint64_t &key, std::string &value) {
          s.value8b(key);
          s.text1b(value, static_cast<std::size_t>(limits.string_size));
        });
}
template <typename S>
static inline void serializeBoolAsByte(S &s, bool &value) {
  uint8_t rawValue = value ? 1u : 0u;
  s.value1b(rawValue);
  value = rawValue != 0u;
}

struct MapHeader {
  std::string vendor_name;
  std::string version_info;
  std::string map_file_major_minor_version;
  std::string architecture_name;
  std::string target_vendor_name;
  std::string os_name;
  std::string link_type;
  std::string cpu_arch_version;
  std::string target_triple;
  uint32_t address_size;
  uint32_t max_gp_size;
  uint32_t abi_page_size;
  std::string linker_command_line;
  std::string target_emulation;
  std::string link_launch_directory;
  uint64_t entry_symbol_id;

  template <typename S> void serialize(S &s) {
    serializeStringWithMaxLength(s, vendor_name);
    serializeStringWithMaxLength(s, version_info);
    serializeStringWithMaxLength(s, map_file_major_minor_version);
    serializeStringWithMaxLength(s, architecture_name);
    serializeStringWithMaxLength(s, target_vendor_name);
    serializeStringWithMaxLength(s, os_name);
    serializeStringWithMaxLength(s, link_type);
    serializeStringWithMaxLength(s, cpu_arch_version);
    serializeStringWithMaxLength(s, target_triple);
    s.value4b(address_size);
    s.value4b(max_gp_size);
    s.value4b(abi_page_size);
    serializeStringWithMaxLength(s, linker_command_line);
    serializeStringWithMaxLength(s, target_emulation);
    serializeStringWithMaxLength(s, link_launch_directory);
    s.value8b(entry_symbol_id);
  }
};

struct Segment {
  uint32_t segment_name_id{};
  uint32_t segment_type{};
  uint64_t virtual_address{};
  uint64_t physical_address{};
  uint64_t segment_offset{};
  uint32_t segment_permissions{};
  uint64_t segment_file_size{};
  uint64_t segment_memory_size{};
  uint64_t segment_alignment{};
  std::vector<uint32_t> output_section_id;

  template <typename S> void serialize(S &s) {
    s.value4b(segment_name_id);
    s.value4b(segment_type);
    s.value8b(virtual_address);
    s.value8b(physical_address);
    s.value8b(segment_offset);
    s.value4b(segment_permissions);
    s.value8b(segment_file_size);
    s.value8b(segment_memory_size);
    s.value8b(segment_alignment);
    serializeVectorWithMaxElements(s, output_section_id);
  }
};

struct ELFTypes {
  std::map<uint64_t, std::string> elf_section_types;
  std::map<uint64_t, std::string> elf_segment_types;
  std::map<uint64_t, std::string> elf_section_flags;
  std::map<uint64_t, std::string> elf_segment_flags;

  template <typename S> void serialize(S &s) {
    serializeELFTypeMapWithMaxElements(s, elf_section_types);
    serializeELFTypeMapWithMaxElements(s, elf_segment_types);
    serializeELFTypeMapWithMaxElements(s, elf_section_flags);
    serializeELFTypeMapWithMaxElements(s, elf_segment_flags);
  }
};

struct Rule {
  enum RuleKind {
    DONTMOVE,
    KEEP,
    KEEP_DONTMOVE,
    NOKEEP,
    SPECIAL_NOKEEP,
    SPECIAL_KEEP,
  };

  uint32_t rule_id{};
  uint64_t output_section_id{};
  uint32_t rule_string_id{};
  RuleKind rule_kind{DONTMOVE};
  uint32_t rule_matched_count{};
  uint32_t matched_time{};
  bool is_internal{};
  bool is_linker_inserted{};
  bool is_keep{};
  bool has_expressions{};
  bool does_expression_modify_dot{};

  template <typename S> void serialize(S &s) {
    s.value4b(rule_id);
    s.value8b(output_section_id);
    s.value4b(rule_string_id);
    s.value4b(rule_kind);
    s.value4b(rule_matched_count);
    s.value4b(matched_time);
    serializeBoolAsByte(s, is_internal);
    serializeBoolAsByte(s, is_linker_inserted);
    serializeBoolAsByte(s, is_keep);
    serializeBoolAsByte(s, has_expressions);
    serializeBoolAsByte(s, does_expression_modify_dot);
  }
};

struct MemoryRegion {
  uint32_t memory_region_name_id{};
  uint64_t origin{};
  uint64_t length{};
  uint32_t attributes_id{};

  template <typename S> void serialize(S &s) {
    s.value4b(memory_region_name_id);
    s.value8b(origin);
    s.value8b(length);
    s.value4b(attributes_id);
  }
};

struct OutputSection {
  enum SectionDescType {
    LOAD,
    NOLOAD,
    DSECT,
    COPY,
    INFO,
    OVERLAY,
    PROGBITS,
    COMPRESS_RO,
    COMPRESS_RW,
    UNINIT,
    DEFAULT_TYPE,
  };
  enum Constraint { NO_CONSTRAINT, ONLY_IF_RO, ONLY_IF_RW };
  uint32_t output_section_name_id;
  uint64_t virtual_address;
  uint64_t output_section_offset;
  uint64_t physical_address;
  uint32_t output_section_alignment;
  uint64_t output_section_size;
  uint32_t output_section_type;
  uint32_t output_section_permissions;
  SectionDescType section_desc_type;
  bool has_flag;
  bool has_lma;
  bool has_vma;
  bool has_alignment;
  bool has_sub_alignment;
  bool has_plugin;
  Constraint constraint;
  bool has_region;
  bool has_lma_region;
  bool has_phdrs;
  bool has_fill_expr;
  uint64_t user_lma;
  uint64_t user_vma;
  uint64_t user_alignment;
  uint64_t sub_alignment;
  uint64_t fill_expr;
  std::vector<uint32_t> PHDRS;
  std::vector<uint32_t> rule_id;
  uint64_t output_elf_section_id;
  uint32_t entry_size;
  std::vector<uint32_t> segment_id;
  uint32_t unmatched_count;
  uint64_t link_index;
  uint64_t section_info;
  uint32_t memory_region_vma_id{};
  uint32_t memory_region_lma_id{};

  template <typename S> void serialize(S &s) {
    s.value4b(output_section_name_id);
    s.value8b(virtual_address);
    s.value8b(output_section_offset);
    s.value8b(physical_address);
    s.value4b(output_section_alignment);
    s.value8b(output_section_size);
    s.value4b(output_section_type);
    s.value4b(output_section_permissions);
    s.value4b(section_desc_type);
    serializeBoolAsByte(s, has_flag);
    serializeBoolAsByte(s, has_lma);
    serializeBoolAsByte(s, has_vma);
    serializeBoolAsByte(s, has_alignment);
    serializeBoolAsByte(s, has_sub_alignment);
    serializeBoolAsByte(s, has_plugin);
    s.value4b(constraint);
    serializeBoolAsByte(s, has_region);
    serializeBoolAsByte(s, has_lma_region);
    serializeBoolAsByte(s, has_phdrs);
    serializeBoolAsByte(s, has_fill_expr);
    s.value8b(user_lma);
    s.value8b(user_vma);
    s.value8b(user_alignment);
    s.value8b(sub_alignment);
    s.value8b(fill_expr);
    serializeVectorWithMaxElements(s, PHDRS);
    serializeVectorWithMaxElements(s, rule_id);
    s.value8b(output_elf_section_id);
    s.value4b(entry_size);
    serializeVectorWithMaxElements(s, segment_id);
    s.value4b(unmatched_count);
    s.value8b(link_index);
    s.value8b(section_info);
    s.value4b(memory_region_vma_id);
    s.value4b(memory_region_lma_id);
  }
};

struct OutputSectionPadding {
  uint64_t start_offset{};
  uint64_t end_offset{};
  uint64_t fill_value{};
  uint64_t output_section_id{};
  bool is_alignment{};

  template <typename S> void serialize(S &s) {
    s.value8b(start_offset);
    s.value8b(end_offset);
    s.value8b(fill_value);
    s.value8b(output_section_id);
    serializeBoolAsByte(s, is_alignment);
  }
};

struct InputTable {
  uint32_t member_or_object_file_id{};
  uint32_t archive_file_entry_id{};
  uint64_t input_file_size{};

  template <typename S> void serialize(S &s) {
    s.value4b(member_or_object_file_id);
    s.value4b(archive_file_entry_id);
    s.value8b(input_file_size);
  }
};

struct InputSection {
  uint64_t input_section_id{};
  uint64_t virtual_address{};
  uint64_t physical_address{};
  uint64_t section_offset{};
  uint64_t section_size{};
  uint32_t input_file_id{};
  uint32_t elf_section_type{};
  uint32_t elf_section_flag{};
  uint32_t section_alignment{};
  uint32_t discarded_kind{};
  uint32_t section_origin_kind{};
  uint32_t entry_size{};
  uint64_t output_section_id{};
  uint64_t link_index{};
  uint64_t section_info{};
  uint32_t linker_script_rule_id{};

  template <typename S> void serialize(S &s) {
    s.value8b(input_section_id);
    s.value8b(virtual_address);
    s.value8b(physical_address);
    s.value8b(section_offset);
    s.value8b(section_size);
    s.value4b(input_file_id);
    s.value4b(elf_section_type);
    s.value4b(elf_section_flag);
    s.value4b(section_alignment);
    s.value4b(discarded_kind);
    s.value4b(section_origin_kind);
    s.value4b(entry_size);
    s.value8b(output_section_id);
    s.value8b(link_index);
    s.value8b(section_info);
    s.value4b(linker_script_rule_id);
  }
};

struct Fragment {
  uint32_t fragment_type{};
  uint64_t fragment_size{};
  uint64_t fragment_owning_section_id{};

  template <typename S> void serialize(S &s) {
    s.value4b(fragment_type);
    s.value8b(fragment_size);
    s.value8b(fragment_owning_section_id);
  }
};

struct Symbol {
  uint32_t symbol_name_id{};
  uint64_t symbol_value{};
  uint64_t input_section_id{};
  uint32_t symbol_size{};
  uint32_t input_file_id{};
  uint32_t symbol_binding{};
  bool is_common{};
  bool is_no_type{};
  bool is_object_type{};
  bool is_function_type{};
  bool is_section_type{};
  bool is_file_type{};

  template <typename S> void serialize(S &s) {
    s.value4b(symbol_name_id);
    s.value8b(symbol_value);
    s.value8b(input_section_id);
    s.value4b(symbol_size);
    s.value4b(input_file_id);
    s.value4b(symbol_binding);
    serializeBoolAsByte(s, is_common);
    serializeBoolAsByte(s, is_no_type);
    serializeBoolAsByte(s, is_object_type);
    serializeBoolAsByte(s, is_function_type);
    serializeBoolAsByte(s, is_section_type);
    serializeBoolAsByte(s, is_file_type);
  }
};

struct CommonSymbol {
  uint32_t common_symbol_id{};
  uint32_t symbol_size{};
  uint64_t output_section_id{};
  bool is_garbage_collected{};
  uint32_t input_file_id{};
  uint64_t resolved_symbol_id{};

  template <typename S> void serialize(S &s) {
    s.value4b(common_symbol_id);
    s.value4b(symbol_size);
    s.value8b(output_section_id);
    serializeBoolAsByte(s, is_garbage_collected);
    s.value4b(input_file_id);
    s.value8b(resolved_symbol_id);
  }
};

struct Trampoline {
  uint64_t trampoline_symbol_id{};
  uint64_t target_symbol_id{};
  uint64_t output_section_id{};

  template <typename S> void serialize(S &s) {
    s.value8b(trampoline_symbol_id);
    s.value8b(target_symbol_id);
    s.value8b(output_section_id);
  }
};

struct LinkerScriptFile {
  uint32_t file_id{};
  std::string file_path;
  std::string file_contents;
  bool is_found{};

  template <typename S> void serialize(S &s) {
    s.value4b(file_id);
    serializeStringWithMaxLength(s, file_path);
    s.text1b(file_contents, LinkerScriptContentsSize);
    serializeBoolAsByte(s, is_found);
  }
};

struct MapFile {
  MapHeader header;
  std::vector<std::string> strings;
  std::vector<OutputSection> outputSections;
  std::vector<Rule> rules;
  std::vector<Segment> segments;
  std::vector<OutputSectionPadding> outputSectionPaddings;
  std::vector<InputTable> inputTableRecords;
  std::vector<InputSection> inputSections;
  std::vector<Fragment> fragments;
  std::vector<Symbol> resolvedSymbols;
  std::vector<CommonSymbol> commonSymbols;
  std::vector<Trampoline> trampolines;
  std::vector<LinkerScriptFile> linkerScriptFiles;
  ELFTypes elfTypes;
  std::vector<MemoryRegion> memoryRegions;
  template <typename S> void serialize(S &s) {
    s.object(header);
    serializeStringVectorWithMaxElements(s, strings);
    serializeObjectVectorWithMaxElements(s, outputSections);
    serializeObjectVectorWithMaxElements(s, rules);
    serializeObjectVectorWithMaxElements(s, segments);
    serializeObjectVectorWithMaxElements(s, outputSectionPaddings);
    serializeObjectVectorWithMaxElements(s, inputTableRecords);
    serializeObjectVectorWithMaxElements(s, inputSections);
    serializeObjectVectorWithMaxElements(s, fragments);
    serializeObjectVectorWithMaxElements(s, resolvedSymbols);
    serializeObjectVectorWithMaxElements(s, commonSymbols);
    serializeObjectVectorWithMaxElements(s, trampolines);
    serializeObjectVectorWithMaxElements(s, linkerScriptFiles);
    s.object(elfTypes);
    serializeObjectVectorWithMaxElements(s, memoryRegions);
  }
};

} // namespace BinarySchema
} // namespace DMFX

#endif // DMFX_SCHEMA_DMFXBINARYSCHEMA_H
