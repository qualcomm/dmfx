//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Core/LLVMArchiveReader.h>

#include <llvm/BinaryFormat/ELF.h>
#include <llvm/Object/Archive.h>
#include <llvm/Object/Binary.h>
#include <llvm/Object/ELFObjectFile.h>
#include <llvm/Object/ObjectFile.h>
#include <llvm/Support/Casting.h>
#include <llvm/Support/Error.h>

#include <string>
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

std::string normalizeArchiveMemberName(StringRef rawMemberName) {
  std::string name = rawMemberName.str();
  if (!name.empty() && name.back() == '/')
    name.pop_back();
  return name;
}

bool shouldSkipArchiveMember(StringRef memberName) {
  return memberName == "/" || memberName == "//" ||
         memberName.starts_with("__.SYMDEF");
}

template <typename ELFT>
bool readSections(const ELFObjectFile<ELFT> &object, uint32_t memberIndex,
                  const std::string &memberName,
                  std::vector<DMFX::ArchiveSectionInfo> &sections,
                  std::string &errorMessage) {
  const ELFFile<ELFT> &elf = object.getELFFile();
  auto sectionsOrError = elf.sections();
  if (!sectionsOrError) {
    errorMessage = toString(sectionsOrError.takeError());
    return false;
  }

  uint64_t sectionIndex = 0;
  for (const auto &section : *sectionsOrError) {
    auto nameOrError = elf.getSectionName(section);
    if (!nameOrError) {
      errorMessage = toString(nameOrError.takeError());
      return false;
    }

    DMFX::ArchiveSectionInfo info{};
    info.member_index = memberIndex;
    info.member_name = memberName;
    info.section_index = sectionIndex++;
    info.section_name = nameOrError->str();
    info.virtual_address = section.sh_addr;
    info.section_offset = section.sh_offset;
    info.section_size = section.sh_size;
    info.section_flags = section.sh_flags;
    info.section_alignment = section.sh_addralign;
    info.entry_size = section.sh_entsize;
    info.section_type = section.sh_type;
    info.link_index = section.sh_link;
    info.section_info = section.sh_info;
    sections.push_back(std::move(info));
  }

  return true;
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

template <typename ELFT>
bool readSymbols(const ELFObjectFile<ELFT> &object, uint32_t memberIndex,
                 const std::string &memberName,
                 std::vector<DMFX::ArchiveSymbolInfo> &symbols,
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
  // Stripped members carry only .dynsym.
  if (!symbolTable)
    symbolTable = dynamicSymbolTable;

  if (!symbolTable)
    return true;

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
        errorMessage = "Missing extended section index for archive symbol";
        return false;
      }
      sectionIndex = extendedSectionIndices[symbolIndex];
    }

    DMFX::ArchiveSymbolInfo info{};
    info.member_index = memberIndex;
    info.member_name = memberName;
    info.symbol_index = symbolIndex++;
    info.symbol_name = nameOrError->str();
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

    if (info.symbol_name.empty() && info.type == ELF::STT_SECTION) {
      if (sectionIndex > ELF::SHN_UNDEF &&
          sectionIndex < sectionsOrError->size()) {
        info.symbol_name = info.section_name;
      } else {
        info.symbol_name = "<?>";
      }
    }

    symbols.push_back(std::move(info));
  }

  return true;
}

template <typename Callback>
bool withELFObject(const ObjectFile &object, std::string &errorMessage,
                   Callback callback) {
  if (const auto *elf = dyn_cast<ELF32LEObjectFile>(&object))
    return callback(*elf);
  if (const auto *elf = dyn_cast<ELF32BEObjectFile>(&object))
    return callback(*elf);
  if (const auto *elf = dyn_cast<ELF64LEObjectFile>(&object))
    return callback(*elf);
  if (const auto *elf = dyn_cast<ELF64BEObjectFile>(&object))
    return callback(*elf);
  errorMessage = "archive member is not an ELF object";
  return false;
}

} // namespace

namespace DMFX {

bool LLVMArchiveReader::readArchive(const std::string &archiveFile,
                                    std::vector<ArchiveMemberInfo> &members,
                                    std::vector<ArchiveSectionInfo> &sections,
                                    std::vector<ArchiveSymbolInfo> &symbols,
                                    std::string &errorMessage) {
  members.clear();
  sections.clear();
  symbols.clear();
  errorMessage.clear();

  auto binaryOrError = createBinary(archiveFile);
  if (!binaryOrError) {
    errorMessage = toString(binaryOrError.takeError());
    return false;
  }

  const Binary *binary = binaryOrError->getBinary();
  const auto *archive = dyn_cast<Archive>(binary);
  if (!archive) {
    errorMessage = "File is not an archive: " + archiveFile;
    return false;
  }

  Error childError = Error::success();
  uint32_t memberIndex = 0;
  bool parsedAnyELFMember = false;
  for (auto child : archive->children(childError)) {
    auto memberNameOrError = child.getName();
    if (!memberNameOrError) {
      consumeError(memberNameOrError.takeError());
      continue;
    }

    if (shouldSkipArchiveMember(*memberNameOrError))
      continue;

    auto memberBinaryOrError = child.getAsBinary();
    if (!memberBinaryOrError) {
      consumeError(memberBinaryOrError.takeError());
      continue;
    }
    std::unique_ptr<Binary> memberBinary = std::move(*memberBinaryOrError);
    const auto *object = dyn_cast<ObjectFile>(memberBinary.get());
    if (!object)
      continue;

    ArchiveMemberInfo memberInfo{};
    memberInfo.member_index = memberIndex;
    memberInfo.member_name = normalizeArchiveMemberName(*memberNameOrError);

    auto memberBufferOrError = child.getMemoryBufferRef();
    if (memberBufferOrError)
      memberInfo.member_size = memberBufferOrError->getBufferSize();
    else
      consumeError(memberBufferOrError.takeError());

    std::string memberError;
    if (!withELFObject(*object, memberError, [&](const auto &elfObject) {
          memberInfo.file_type = getELFFileType(elfObject);
          if (!readSections(elfObject, memberIndex, memberInfo.member_name,
                            sections, errorMessage))
            return false;
          if (!readSymbols(elfObject, memberIndex, memberInfo.member_name,
                           symbols, errorMessage))
            return false;
          return true;
        })) {
      if (!memberError.empty())
        continue;
      return false;
    }

    parsedAnyELFMember = true;
    members.push_back(std::move(memberInfo));
    ++memberIndex;
  }

  if (childError) {
    errorMessage = toString(std::move(childError));
    return false;
  }

  if (!parsedAnyELFMember) {
    errorMessage = "No ELF members parsed from archive";
    return false;
  }

  return true;
}

} // namespace DMFX
