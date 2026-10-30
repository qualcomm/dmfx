//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#include <dm/Core/TextMapToBinaryConverter.h>

#include <bitsery/adapter/stream.h>
#include <bitsery/bitsery.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>

using namespace DMFX;

namespace {

#define CHECK_FIELD(Expression)                                                \
  do {                                                                         \
    if (!(Expression)) {                                                       \
      std::cerr << "check failed at line " << __LINE__ << ": " #Expression     \
                << "\n";                                                       \
      return 1;                                                                \
    }                                                                          \
  } while (false)

} // namespace

int main() {
  const std::filesystem::path temporaryDirectory =
      std::filesystem::temp_directory_path();
  const std::string textMapPath =
      (temporaryDirectory / "dmfx-converter-unit.map").string();
  const std::string binaryMapPath = textMapPath + ".bin";
  const std::string customBinaryMapPath =
      (temporaryDirectory / "dmfx-converter-unit.custom").string();
  const std::string reproducerMapPath =
      (temporaryDirectory / "dmfx-converter-unit-repro.map").string();
  const std::string reproducerBinaryMapPath = reproducerMapPath + ".bin";

  {
    std::ofstream map(textMapPath);
    CHECK_FIELD(map.good());
    map << "# Linker from Test Vendor Version 9.8.7\n"
           "# Linker based on LLVM version: 19.2\n"
           "# CPU Architecture Version: rv64\n"
           "# Maximum GP size: 8\n"
           "# ABI Page Size: 0x1000\n"
           "# CommandLine : ld.eld -m elf64lriscv -o sample.elf\n"
           "Linker Script and memory map\n"
           "LOAD libsample.a(member.o)\n"
           "Entry point: function_one\n"
           "\n# Output Section and Layout \n"
           "text\t0x1000\t0x40 # Offset: 0x80, LMA: 0x2000, Alignment: "
           "0x10, SubAlign: 0x4, Flags: SHF_ALLOC|SHF_EXECINSTR, Type: "
           "SHT_PROGBITS, Memory : [RAM, ROM]\n"
           "PADDING_ALIGNMENT\t0x1000\t0x10\t0xaa\n"
           ".text.part\t0x1010\t0x10\tlibsample.a(member.o)\t"
           "#SHT_PROGBITS,SHF_ALLOC|SHF_EXECINSTR,16\n"
           "\t0x1010\t\tfunction_one\n"
           ".text.part\t0x1020\t0x20\tlibsample.a(member.o)\t"
           "#SHT_PROGBITS,SHF_ALLOC|SHF_EXECINSTR,16\n"
           "\t0x1020\t\tfunction_two\n";
  }

  TextMapToBinaryConverter converter;
  std::string generatedPath;
  std::string error;
  CHECK_FIELD(converter.convert(textMapPath, generatedPath, error));
  CHECK_FIELD(generatedPath == binaryMapPath);
  {
    std::ifstream generated(generatedPath, std::ios::binary);
    CHECK_FIELD(generated.good());
  }
  std::string customPath = customBinaryMapPath;
  CHECK_FIELD(converter.convert(textMapPath, customPath, error));
  CHECK_FIELD(customPath == customBinaryMapPath);
  {
    std::ifstream customGenerated(customPath, std::ios::binary);
    CHECK_FIELD(customGenerated.good());
  }

  BinarySchema::MapFile mapFile{};
  std::ifstream input(generatedPath, std::ios::binary);
  BinarySchema::MaxSizes limits{BinarySchema::DefaultStringSize,
                                std::numeric_limits<uint32_t>::max()};
  const auto state = bitsery::quickDeserialization(
      limits, bitsery::InputStreamAdapter{input}, mapFile);
  CHECK_FIELD(state.first == bitsery::ReaderError::NoError);

  const auto &header = mapFile.header;
  CHECK_FIELD(header.vendor_name == "Test Vendor");
  CHECK_FIELD(header.version_info == "9.8.7");
  CHECK_FIELD(header.map_file_major_minor_version == "19.2");
  CHECK_FIELD(header.architecture_name == "riscv");
  CHECK_FIELD(header.target_vendor_name.empty());
  CHECK_FIELD(header.os_name.empty());
  CHECK_FIELD(header.link_type.empty());
  CHECK_FIELD(header.cpu_arch_version == "rv64");
  CHECK_FIELD(header.target_triple.empty());
  CHECK_FIELD(header.address_size == 64);
  CHECK_FIELD(header.max_gp_size == 8);
  CHECK_FIELD(header.abi_page_size == 0x1000);
  CHECK_FIELD(header.linker_command_line ==
              "ld.eld -m elf64lriscv -o sample.elf");
  CHECK_FIELD(header.target_emulation == "elf64lriscv");
  CHECK_FIELD(header.link_launch_directory.empty());
  CHECK_FIELD(header.entry_symbol_id == 1);

  CHECK_FIELD(mapFile.strings.size() == 7);
  CHECK_FIELD(mapFile.strings[0].empty());
  CHECK_FIELD(mapFile.strings[1] == "text");
  CHECK_FIELD(mapFile.strings[2] == "libsample.a");
  CHECK_FIELD(mapFile.strings[3] == "member.o");
  CHECK_FIELD(mapFile.strings[4] == ".text.part");

  CHECK_FIELD(mapFile.outputSections.size() == 2);
  const auto &output = mapFile.outputSections[1];
  CHECK_FIELD(output.output_section_name_id == 1);
  CHECK_FIELD(output.virtual_address == 0x1000);
  CHECK_FIELD(output.output_section_offset == 0x80);
  CHECK_FIELD(output.physical_address == 0x2000);
  CHECK_FIELD(output.output_section_alignment == 0x10);
  CHECK_FIELD(output.output_section_size == 0x40);
  CHECK_FIELD(output.output_section_type == 1);
  CHECK_FIELD(output.output_section_permissions == 0x6);
  CHECK_FIELD(output.section_desc_type ==
              BinarySchema::OutputSection::DEFAULT_TYPE);
  CHECK_FIELD(output.has_flag && output.has_lma && output.has_vma);
  CHECK_FIELD(output.has_alignment && output.has_sub_alignment);
  CHECK_FIELD(!output.has_plugin);
  CHECK_FIELD(output.constraint == BinarySchema::OutputSection::NO_CONSTRAINT);
  CHECK_FIELD(!output.has_region && !output.has_lma_region);
  CHECK_FIELD(!output.has_phdrs && !output.has_fill_expr);
  CHECK_FIELD(output.user_lma == 0 && output.user_vma == 0);
  CHECK_FIELD(output.user_alignment == 0 && output.sub_alignment == 4);
  CHECK_FIELD(output.fill_expr == 0 && output.PHDRS.empty());
  CHECK_FIELD(output.rule_id.empty() && output.output_elf_section_id == 1);
  CHECK_FIELD(output.entry_size == 0 && output.segment_id.empty());
  CHECK_FIELD(output.unmatched_count == 0 && output.link_index == 0);
  CHECK_FIELD(output.section_info == 0);
  CHECK_FIELD(output.memory_region_vma_id == 0);
  CHECK_FIELD(output.memory_region_lma_id == 0);

  CHECK_FIELD(mapFile.segments.empty());
  CHECK_FIELD(mapFile.outputSectionPaddings.size() == 1);
  const auto &padding = mapFile.outputSectionPaddings[0];
  CHECK_FIELD(padding.start_offset == 0x0);
  CHECK_FIELD(padding.end_offset == 0x10);
  CHECK_FIELD(padding.fill_value == 0xaa);
  CHECK_FIELD(padding.output_section_id == 1);
  CHECK_FIELD(padding.is_alignment);

  CHECK_FIELD(mapFile.inputTableRecords.size() == 3);
  const auto &archive = mapFile.inputTableRecords[1];
  CHECK_FIELD(archive.member_or_object_file_id == 0);
  CHECK_FIELD(archive.archive_file_entry_id == 2);
  CHECK_FIELD(archive.input_file_size == 0);
  const auto &inputFile = mapFile.inputTableRecords[2];
  CHECK_FIELD(inputFile.member_or_object_file_id == 3);
  CHECK_FIELD(inputFile.archive_file_entry_id == 2);
  CHECK_FIELD(inputFile.input_file_size == 0);

  CHECK_FIELD(mapFile.inputSections.size() == 2);
  const auto &section = mapFile.inputSections[1];
  CHECK_FIELD(section.input_section_id == 4);
  CHECK_FIELD(section.virtual_address == 0x1010);
  CHECK_FIELD(section.physical_address == 0x2010);
  CHECK_FIELD(section.section_offset == 0x10);
  CHECK_FIELD(section.section_size == 0x30);
  CHECK_FIELD(section.input_file_id == 2);
  CHECK_FIELD(section.elf_section_type == 1);
  CHECK_FIELD(section.elf_section_flag == 0x6);
  CHECK_FIELD(section.section_alignment == 16);
  CHECK_FIELD(section.discarded_kind == 0);
  CHECK_FIELD(section.section_origin_kind == 0);
  CHECK_FIELD(section.entry_size == 0);
  CHECK_FIELD(section.output_section_id == 1);
  CHECK_FIELD(section.link_index == 0 && section.section_info == 0);
  CHECK_FIELD(section.linker_script_rule_id == 0);

  CHECK_FIELD(mapFile.fragments.size() == 3);
  CHECK_FIELD(mapFile.fragments[0].fragment_type == 0);
  CHECK_FIELD(mapFile.fragments[0].fragment_size == 0);
  CHECK_FIELD(mapFile.fragments[0].fragment_owning_section_id == 0);
  CHECK_FIELD(mapFile.fragments[1].fragment_type == 0);
  CHECK_FIELD(mapFile.fragments[1].fragment_size == 0x10);
  CHECK_FIELD(mapFile.fragments[1].fragment_owning_section_id == 1);
  CHECK_FIELD(mapFile.fragments[2].fragment_size == 0x20);
  CHECK_FIELD(mapFile.fragments[2].fragment_owning_section_id == 1);

  CHECK_FIELD(mapFile.resolvedSymbols.size() == 3);
  const auto &symbol = mapFile.resolvedSymbols[1];
  CHECK_FIELD(mapFile.strings[symbol.symbol_name_id] == "function_one");
  CHECK_FIELD(symbol.symbol_value == 0x1010);
  CHECK_FIELD(symbol.input_section_id == 1);
  CHECK_FIELD(symbol.symbol_size == 0);
  CHECK_FIELD(symbol.input_file_id == 2);
  CHECK_FIELD(!symbol.is_common && !symbol.is_no_type);
  CHECK_FIELD(!symbol.is_object_type && !symbol.is_function_type);
  CHECK_FIELD(!symbol.is_section_type && !symbol.is_file_type);

  CHECK_FIELD(mapFile.commonSymbols.empty());
  CHECK_FIELD(mapFile.trampolines.empty());

  CHECK_FIELD(mapFile.elfTypes.elf_section_types.at(1) == "SHT_PROGBITS");
  CHECK_FIELD(mapFile.elfTypes.elf_section_types.at(0x70000003) ==
              "SHT_RISCV_ATTRIBUTES");
  CHECK_FIELD(mapFile.elfTypes.elf_segment_types.at(1) == "PT_LOAD");
  CHECK_FIELD(mapFile.elfTypes.elf_section_flags.at(4) == "SHF_EXECINSTR");
  CHECK_FIELD(mapFile.elfTypes.elf_segment_flags.at(4) == "PF_R");

  CHECK_FIELD(converter.informationalMessages().size() == 7);
  CHECK_FIELD(converter.informationalMessages()[0].find("MapHeader") !=
              std::string::npos);
  CHECK_FIELD(converter.informationalMessages()[6].find("Trampoline") !=
              std::string::npos);

  {
    std::ofstream map(reproducerMapPath);
    CHECK_FIELD(map.good());
    map << "# Linker from Test Vendor Version 9.8.7\n"
           "# Linker based on LLVM version: 19.2\n"
           "# CPU Architecture Version: hexagonv75\n"
           "# Maximum GP size: 8\n"
           "# ABI Page Size: 0x1000\n"
           "Linker Script and memory map\n"
           "LOAD libsample.a(member.o)(objects/member.o)[RVC]\n"
           "Entry point: function_one\n"
           "\n# Output Section and Layout \n"
           "text\t0x1000\t0x10 # Offset: 0x80, LMA: 0x2000, Alignment: "
           "0x10, Flags: SHF_ALLOC|SHF_EXECINSTR|SHF_HEX_GPREL, Type: "
           "SHT_HEXAGON_ATTRIBUTES\n"
           ".text.part\t0x1000\t0x10\tlibsample.a(member.o)\t"
           "#SHT_HEXAGON_ATTRIBUTES,NONE,16\n"
           "\t0x1000\t\tfunction_one\n";
  }

  std::string reproducerOutputPath;
  CHECK_FIELD(
      converter.convert(reproducerMapPath, reproducerOutputPath, error));
  CHECK_FIELD(reproducerOutputPath == reproducerBinaryMapPath);
  BinarySchema::MapFile reproducerMapFile{};
  std::ifstream reproducerInput(reproducerOutputPath, std::ios::binary);
  const auto reproducerState = bitsery::quickDeserialization(
      limits, bitsery::InputStreamAdapter{reproducerInput}, reproducerMapFile);
  CHECK_FIELD(reproducerState.first == bitsery::ReaderError::NoError);
  CHECK_FIELD(reproducerMapFile.inputTableRecords.size() == 3);
  const auto &reproducerArchive = reproducerMapFile.inputTableRecords[1];
  const auto &reproducerMember = reproducerMapFile.inputTableRecords[2];
  CHECK_FIELD(
      reproducerMapFile.strings[reproducerArchive.archive_file_entry_id] ==
      "libsample.a");
  CHECK_FIELD(
      reproducerMapFile.strings[reproducerMember.archive_file_entry_id] ==
      "libsample.a");
  CHECK_FIELD(
      reproducerMapFile.strings[reproducerMember.member_or_object_file_id] ==
      "member.o");
  CHECK_FIELD(reproducerMapFile.inputSections.size() == 2);
  CHECK_FIELD(reproducerMapFile.header.architecture_name == "hexagon");
  CHECK_FIELD(reproducerMapFile.outputSections[1].output_section_type ==
              0x70000003);
  CHECK_FIELD(reproducerMapFile.outputSections[1].output_section_permissions ==
              0x10000006);
  CHECK_FIELD(reproducerMapFile.inputSections[1].elf_section_type ==
              0x70000003);
  CHECK_FIELD(reproducerMapFile.elfTypes.elf_section_types.at(0x70000003) ==
              "SHT_HEXAGON_ATTRIBUTES");
  CHECK_FIELD(reproducerMapFile.elfTypes.elf_section_flags.at(0x10000000) ==
              "SHF_HEX_GPREL");
  CHECK_FIELD(reproducerMapFile.resolvedSymbols.size() == 2);

  std::remove(textMapPath.c_str());
  std::remove(binaryMapPath.c_str());
  std::remove(customBinaryMapPath.c_str());
  std::remove(reproducerMapPath.c_str());
  std::remove(reproducerBinaryMapPath.c_str());
  return 0;
}
