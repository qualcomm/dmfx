//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CORE_LLVMELFREADER_H
#define DM_CORE_LLVMELFREADER_H

#include <cstdint>
#include <string>
#include <vector>

namespace DMFX {

enum class ELFFileType : uint8_t {
  Unknown,
  Relocatable,
  Executable,
  SharedObject,
};

struct ELFOutputSectionInfo {
  std::string name;
  uint64_t index = 0;
  uint64_t virtual_address = 0;
  uint64_t output_section_offset = 0;
  uint64_t output_section_size = 0;
  uint64_t output_section_permissions = 0;
  uint64_t output_section_alignment = 0;
  uint64_t entry_size = 0;
  uint32_t output_section_type = 0;
  uint64_t link_index = 0;
  uint64_t section_info = 0;
};

struct ELFSymbolInfo {
  uint64_t index = 0;
  std::string name;
  uint64_t value = 0;
  uint64_t size = 0;
  std::string binding_name;
  uint32_t binding = 0;
  std::string type_name;
  uint32_t type = 0;
  uint64_t other = 0;
  std::string section_name;
  uint64_t section_index = 0;
};

struct ELFProgramHeaderInfo {
  uint64_t index = 0;
  std::string type_name;
  uint32_t type = 0;
  uint64_t offset = 0;
  uint64_t virtual_address = 0;
  uint64_t physical_address = 0;
  uint64_t file_size = 0;
  uint64_t memory_size = 0;
  uint32_t flags = 0;
  uint64_t alignment = 0;
};

class LLVMELFReader {
public:
  static bool readFileType(const std::string &elfFile, ELFFileType &fileType,
                           std::string &errorMessage);

  static bool readOutputSections(const std::string &elfFile,
                                 std::vector<ELFOutputSectionInfo> &sections,
                                 std::string &errorMessage);

  static bool readSymbols(const std::string &elfFile,
                          std::vector<ELFSymbolInfo> &symbols,
                          std::string &errorMessage);

  static bool
  readProgramHeaders(const std::string &elfFile,
                     std::vector<ELFProgramHeaderInfo> &programHeaders,
                     std::string &errorMessage);
};

} // Namespace DMFX

#endif // DM_CORE_LLVMELFREADER_H
