//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Core/LLVMELFReader.h>

#include <llvm/BinaryFormat/ELF.h>
#include <llvm/Object/ELFObjectFile.h>
#include <llvm/Object/ObjectFile.h>
#include <llvm/Support/Casting.h>
#include <llvm/Support/Error.h>

#include <utility>

namespace {

using namespace llvm;
using namespace llvm::object;

std::string symbolBindingName(uint8_t binding) {
  switch (binding) {
  case ELF::STB_LOCAL:
    return "Local";
  case ELF::STB_GLOBAL:
    return "Global";
  case ELF::STB_WEAK:
    return "Weak";
  case ELF::STB_GNU_UNIQUE:
    return "Unique";
  default:
    if (binding >= ELF::STB_LOPROC && binding <= ELF::STB_HIPROC)
      return "Processor Specific";
    if (binding >= ELF::STB_LOOS && binding <= ELF::STB_HIOS)
      return "Operating System Specific";
    return "Unknown";
  }
}

std::string symbolTypeName(uint32_t machine, uint8_t type) {
  switch (type) {
  case ELF::STT_NOTYPE:
    return "None";
  case ELF::STT_OBJECT:
    return "Object";
  case ELF::STT_FUNC:
    return "Function";
  case ELF::STT_SECTION:
    return "Section";
  case ELF::STT_FILE:
    return "File";
  case ELF::STT_COMMON:
    return "Common";
  case ELF::STT_TLS:
    return "TLS";
  case ELF::STT_GNU_IFUNC:
    return machine == ELF::EM_AMDGPU ? "AMDGPU_HSA_KERNEL" : "GNU_IFunc";
  default:
    if (type >= ELF::STT_LOPROC && type <= ELF::STT_HIPROC)
      return "Processor Specific";
    if (type >= ELF::STT_LOOS && type <= ELF::STT_HIOS)
      return "Operating System Specific";
    return "Unknown";
  }
}

std::string specialSectionName(uint32_t index) {
  switch (index) {
  case ELF::SHN_UNDEF:
    return "Undefined";
  case ELF::SHN_ABS:
    return "Absolute";
  case ELF::SHN_COMMON:
    return "Common";
  default:
    if (index >= ELF::SHN_LOPROC && index <= ELF::SHN_HIPROC)
      return "Processor Specific";
    if (index >= ELF::SHN_LOOS && index <= ELF::SHN_HIOS)
      return "Operating System Specific";
    return "Reserved";
  }
}

std::string programHeaderTypeName(uint32_t machine, uint32_t type) {
  switch (type) {
  case ELF::PT_NULL:
    return "PT_NULL";
  case ELF::PT_LOAD:
    return "PT_LOAD";
  case ELF::PT_DYNAMIC:
    return "PT_DYNAMIC";
  case ELF::PT_INTERP:
    return "PT_INTERP";
  case ELF::PT_NOTE:
    return "PT_NOTE";
  case ELF::PT_SHLIB:
    return "PT_SHLIB";
  case ELF::PT_PHDR:
    return "PT_PHDR";
  case ELF::PT_TLS:
    return "PT_TLS";
  case ELF::PT_GNU_EH_FRAME:
    return "PT_GNU_EH_FRAME";
  case ELF::PT_GNU_STACK:
    return "PT_GNU_STACK";
  case ELF::PT_GNU_RELRO:
    return "PT_GNU_RELRO";
  case ELF::PT_GNU_PROPERTY:
    return "PT_GNU_PROPERTY";
  case ELF::PT_OPENBSD_RANDOMIZE:
    return "PT_OPENBSD_RANDOMIZE";
  case ELF::PT_OPENBSD_WXNEEDED:
    return "PT_OPENBSD_WXNEEDED";
  case ELF::PT_OPENBSD_BOOTDATA:
    return "PT_OPENBSD_BOOTDATA";
  default:
    break;
  }

  if (machine == ELF::EM_ARM) {
    if (type == ELF::PT_ARM_ARCHEXT)
      return "PT_ARM_ARCHEXT";
    if (type == ELF::PT_ARM_EXIDX)
      return "PT_ARM_EXIDX";
  }

  if (machine == ELF::EM_AARCH64 && type == ELF::PT_AARCH64_MEMTAG_MTE)
    return "PT_AARCH64_MEMTAG_MTE";

  if (machine == ELF::EM_MIPS) {
    if (type == ELF::PT_MIPS_REGINFO)
      return "PT_MIPS_REGINFO";
    if (type == ELF::PT_MIPS_RTPROC)
      return "PT_MIPS_RTPROC";
    if (type == ELF::PT_MIPS_OPTIONS)
      return "PT_MIPS_OPTIONS";
    if (type == ELF::PT_MIPS_ABIFLAGS)
      return "PT_MIPS_ABIFLAGS";
  }

  if (machine == ELF::EM_RISCV && type == ELF::PT_RISCV_ATTRIBUTES)
    return "PT_RISCV_ATTRIBUTES";

  if (type >= ELF::PT_LOPROC && type <= ELF::PT_HIPROC)
    return "Processor Specific";
  if (type >= ELF::PT_LOOS && type <= ELF::PT_HIOS)
    return "Operating System Specific";
  return "Unknown";
}

template <typename ELFT>
bool readSections(const ELFObjectFile<ELFT> &object,
                  std::vector<DMFX::ELFOutputSectionInfo> &sections,
                  std::string &errorMessage) {
  const ELFFile<ELFT> &elf = object.getELFFile();
  auto sectionsOrError = elf.sections();
  if (!sectionsOrError) {
    errorMessage = toString(sectionsOrError.takeError());
    return false;
  }

  uint64_t index = 0;
  for (const auto &section : *sectionsOrError) {
    auto nameOrError = elf.getSectionName(section);
    if (!nameOrError) {
      errorMessage = toString(nameOrError.takeError());
      return false;
    }

    DMFX::ELFOutputSectionInfo info{};
    info.name = nameOrError->str();
    info.index = index++;
    info.virtual_address = section.sh_addr;
    info.output_section_offset = section.sh_offset;
    info.output_section_size = section.sh_size;
    info.output_section_permissions = section.sh_flags;
    info.output_section_alignment = section.sh_addralign;
    info.entry_size = section.sh_entsize;
    info.output_section_type = section.sh_type;
    info.link_index = section.sh_link;
    info.section_info = section.sh_info;
    sections.push_back(std::move(info));
  }

  if (sections.empty()) {
    errorMessage = "No sections parsed from ELF file";
    return false;
  }
  return true;
}

template <typename ELFT>
bool readSymbols(const ELFObjectFile<ELFT> &object,
                 std::vector<DMFX::ELFSymbolInfo> &symbols,
                 std::string &errorMessage) {
  const ELFFile<ELFT> &elf = object.getELFFile();
  auto sectionsOrError = elf.sections();
  if (!sectionsOrError) {
    errorMessage = toString(sectionsOrError.takeError());
    return false;
  }

  const typename ELFT::Shdr *symbolTable = nullptr;
  const typename ELFT::Shdr *dynamicSymbolTable = nullptr;
  for (const auto &section : *sectionsOrError) {
    if (!symbolTable && section.sh_type == ELF::SHT_SYMTAB)
      symbolTable = &section;
    if (!dynamicSymbolTable && section.sh_type == ELF::SHT_DYNSYM)
      dynamicSymbolTable = &section;
  }
  // Stripped executables/shared objects carry only .dynsym.
  if (!symbolTable)
    symbolTable = dynamicSymbolTable;

  if (!symbolTable) {
    errorMessage = "No symbols parsed from ELF file";
    return false;
  }

  const uint64_t symbolTableIndex = symbolTable - sectionsOrError->begin();
  const typename ELFT::Shdr *sectionIndexTable = nullptr;
  for (const auto &section : *sectionsOrError) {
    if (section.sh_type == ELF::SHT_SYMTAB_SHNDX &&
        section.sh_link == symbolTableIndex) {
      sectionIndexTable = &section;
      break;
    }
  }

  auto rawSymbolsOrError = elf.symbols(symbolTable);
  if (!rawSymbolsOrError) {
    errorMessage = toString(rawSymbolsOrError.takeError());
    return false;
  }

  ArrayRef<typename ELFT::Word> extendedSectionIndices;
  if (sectionIndexTable) {
    auto indicesOrError = elf.getSHNDXTable(*sectionIndexTable);
    if (!indicesOrError) {
      errorMessage = toString(indicesOrError.takeError());
      return false;
    }
    extendedSectionIndices = *indicesOrError;
  }

  uint64_t symbolIndex = 0;
  for (const auto &symbol : *rawSymbolsOrError) {
    const ELFSymbolRef symbolRef =
        object.toSymbolRef(symbolTable, static_cast<unsigned>(symbolIndex));
    auto nameOrError = symbolRef.getName();
    if (!nameOrError) {
      errorMessage = toString(nameOrError.takeError());
      return false;
    }

    uint32_t sectionIndex = symbol.st_shndx;
    if (sectionIndex == ELF::SHN_XINDEX) {
      if (symbolIndex >= extendedSectionIndices.size()) {
        errorMessage = "Missing extended section index for ELF symbol";
        return false;
      }
      sectionIndex = extendedSectionIndices[symbolIndex];
    }

    DMFX::ELFSymbolInfo info{};
    info.index = symbolIndex++;
    info.name = nameOrError->str();
    info.value = symbol.st_value;
    info.size = symbol.st_size;
    info.binding = symbol.getBinding();
    info.binding_name = symbolBindingName(info.binding);
    info.type = symbol.getType();
    info.type_name = symbolTypeName(elf.getHeader().e_machine, info.type);
    info.other = symbol.st_other;
    info.section_index = sectionIndex;

    if (sectionIndex == ELF::SHN_UNDEF || sectionIndex >= ELF::SHN_LORESERVE) {
      info.section_name = specialSectionName(sectionIndex);
    } else if (sectionIndex < sectionsOrError->size()) {
      auto sectionNameOrError =
          elf.getSectionName((*sectionsOrError)[sectionIndex]);
      if (!sectionNameOrError) {
        errorMessage = toString(sectionNameOrError.takeError());
        return false;
      }
      info.section_name = sectionNameOrError->str();
    }

    if (info.name.empty() && info.type == ELF::STT_SECTION) {
      if (sectionIndex > ELF::SHN_UNDEF &&
          sectionIndex < sectionsOrError->size()) {
        info.name = info.section_name;
      } else {
        info.name = "<?>";
      }
    }

    symbols.push_back(std::move(info));
  }

  if (symbols.empty()) {
    errorMessage = "No symbols parsed from ELF file";
    return false;
  }
  return true;
}

template <typename ELFT>
bool readProgramHeaders(const ELFObjectFile<ELFT> &object,
                        std::vector<DMFX::ELFProgramHeaderInfo> &programHeaders,
                        std::string &errorMessage) {
  const ELFFile<ELFT> &elf = object.getELFFile();
  auto programHeadersOrError = elf.program_headers();
  if (!programHeadersOrError) {
    errorMessage = toString(programHeadersOrError.takeError());
    return false;
  }

  const uint32_t machine = elf.getHeader().e_machine;
  uint64_t index = 0;
  for (const auto &programHeader : *programHeadersOrError) {
    DMFX::ELFProgramHeaderInfo info{};
    info.index = index++;
    info.type = programHeader.p_type;
    info.type_name = programHeaderTypeName(machine, info.type);
    info.offset = programHeader.p_offset;
    info.virtual_address = programHeader.p_vaddr;
    info.physical_address = programHeader.p_paddr;
    info.file_size = programHeader.p_filesz;
    info.memory_size = programHeader.p_memsz;
    info.flags = programHeader.p_flags;
    info.alignment = programHeader.p_align;
    programHeaders.push_back(std::move(info));
  }

  if (programHeaders.empty()) {
    errorMessage = "No program headers parsed from ELF file";
    return false;
  }
  return true;
}

template <typename Callback>
bool withELFObject(const std::string &elfFile, std::string &errorMessage,
                   Callback callback) {
  auto objectOrError = ObjectFile::createObjectFile(elfFile);
  if (!objectOrError) {
    errorMessage = toString(objectOrError.takeError());
    return false;
  }

  const ObjectFile *object = objectOrError->getBinary();
  if (const auto *elf = dyn_cast<ELF32LEObjectFile>(object))
    return callback(*elf);
  if (const auto *elf = dyn_cast<ELF32BEObjectFile>(object))
    return callback(*elf);
  if (const auto *elf = dyn_cast<ELF64LEObjectFile>(object))
    return callback(*elf);
  if (const auto *elf = dyn_cast<ELF64BEObjectFile>(object))
    return callback(*elf);

  errorMessage = "File is not an ELF object: " + elfFile;
  return false;
}

template <typename ELFT>
DMFX::ELFFileType getELFFileType(const ELFObjectFile<ELFT> &object) {
  switch (static_cast<const ELFObjectFileBase &>(object).getEType()) {
  case ELF::ET_REL:
    return DMFX::ELFFileType::Relocatable;
  case ELF::ET_EXEC:
    return DMFX::ELFFileType::Executable;
  case ELF::ET_DYN:
    return DMFX::ELFFileType::SharedObject;
  default:
    return DMFX::ELFFileType::Unknown;
  }
}

} // namespace

namespace DMFX {

bool LLVMELFReader::readFileType(const std::string &elfFile,
                                 ELFFileType &fileType,
                                 std::string &errorMessage) {
  fileType = ELFFileType::Unknown;
  errorMessage.clear();
  return withELFObject(elfFile, errorMessage, [&](const auto &object) {
    fileType = getELFFileType(object);
    return true;
  });
}

bool LLVMELFReader::readOutputSections(
    const std::string &elfFile, std::vector<ELFOutputSectionInfo> &sections,
    std::string &errorMessage) {
  sections.clear();
  errorMessage.clear();
  return withELFObject(elfFile, errorMessage, [&](const auto &object) {
    return readSections(object, sections, errorMessage);
  });
}

bool LLVMELFReader::readSymbols(const std::string &elfFile,
                                std::vector<ELFSymbolInfo> &symbols,
                                std::string &errorMessage) {
  symbols.clear();
  errorMessage.clear();
  return withELFObject(elfFile, errorMessage, [&](const auto &object) {
    return ::readSymbols(object, symbols, errorMessage);
  });
}

bool LLVMELFReader::readProgramHeaders(
    const std::string &elfFile,
    std::vector<ELFProgramHeaderInfo> &programHeaders,
    std::string &errorMessage) {
  programHeaders.clear();
  errorMessage.clear();
  return withELFObject(elfFile, errorMessage, [&](const auto &object) {
    return ::readProgramHeaders(object, programHeaders, errorMessage);
  });
}

} // Namespace DMFX
