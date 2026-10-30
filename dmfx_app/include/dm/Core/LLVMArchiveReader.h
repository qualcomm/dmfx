//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CORE_LLVMARCHIVEREADER_H
#define DM_CORE_LLVMARCHIVEREADER_H

#include <dm/Core/LLVMELFReader.h>

#include <cstdint>
#include <string>
#include <vector>

namespace DMFX {

struct ArchiveMemberInfo {
  uint32_t member_index = 0;
  std::string member_name;
  uint64_t member_size = 0;
  ELFFileType file_type = ELFFileType::Unknown;
};

struct ArchiveSectionInfo {
  uint32_t member_index = 0;
  std::string member_name;
  uint64_t section_index = 0;
  std::string section_name;
  uint64_t virtual_address = 0;
  uint64_t section_offset = 0;
  uint64_t section_size = 0;
  uint64_t section_flags = 0;
  uint64_t section_alignment = 0;
  uint64_t entry_size = 0;
  uint32_t section_type = 0;
  uint64_t link_index = 0;
  uint64_t section_info = 0;
};

struct ArchiveSymbolInfo {
  uint32_t member_index = 0;
  std::string member_name;
  uint64_t symbol_index = 0;
  std::string symbol_name;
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

class LLVMArchiveReader {
public:
  static bool readArchive(const std::string &archiveFile,
                          std::vector<ArchiveMemberInfo> &members,
                          std::vector<ArchiveSectionInfo> &sections,
                          std::vector<ArchiveSymbolInfo> &symbols,
                          std::string &errorMessage);
};

} // namespace DMFX

#endif // DM_CORE_LLVMARCHIVEREADER_H
