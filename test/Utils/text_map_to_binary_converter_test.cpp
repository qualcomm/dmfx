//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include "gtest_support.h"

#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>
#include <dm/Core/TextMapToBinaryConverter.h>

#include <bitsery/adapter/stream.h>
#include <bitsery/bitsery.h>

#include <QTemporaryDir>

#include <fstream>
#include <iostream>
#include <limits>
#include <string>

using namespace DMFX;

class TextMapConverter : public testing::Test {
protected:
  void SetUp() override {
    ASSERT_TRUE(temporaryDirectory.isValid());
    textMapPath = temporaryDirectory.filePath("unit.map").toStdString();
    binaryMapPath = textMapPath + ".bin";
    customBinaryMapPath =
        temporaryDirectory.filePath("unit.custom").toStdString();
    reproducerMapPath =
        temporaryDirectory.filePath("reproducer.map").toStdString();
    reproducerBinaryMapPath = reproducerMapPath + ".bin";
  }

  QTemporaryDir temporaryDirectory;
  std::string textMapPath;
  std::string binaryMapPath;
  std::string customBinaryMapPath;
  std::string reproducerMapPath;
  std::string reproducerBinaryMapPath;
};

TEST_F(TextMapConverter, RecordedFieldsAndCustomOutput) {
  {
    std::ofstream map(textMapPath);
    ASSERT_TRUE(map.good());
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
  ASSERT_TRUE(converter.convert(textMapPath, generatedPath, error));
  ASSERT_EQ(binaryMapPath, generatedPath);
  {
    std::ifstream generated(generatedPath, std::ios::binary);
    ASSERT_TRUE(generated.good());
  }
  std::string customPath = customBinaryMapPath;
  ASSERT_TRUE(converter.convert(textMapPath, customPath, error));
  ASSERT_EQ(customBinaryMapPath, customPath);
  {
    std::ifstream customGenerated(customPath, std::ios::binary);
    ASSERT_TRUE(customGenerated.good());
  }

  BinarySchema::MapFile mapFile{};
  std::ifstream input(generatedPath, std::ios::binary);
  BinarySchema::MaxSizes limits{BinarySchema::DefaultStringSize,
                                std::numeric_limits<uint32_t>::max()};
  const auto state = bitsery::quickDeserialization(
      limits, bitsery::InputStreamAdapter{input}, mapFile);
  ASSERT_EQ(bitsery::ReaderError::NoError, state.first);

  const auto &header = mapFile.header;
  ASSERT_EQ("Test Vendor", header.vendor_name);
  ASSERT_EQ("9.8.7", header.version_info);
  ASSERT_EQ("19.2", header.map_file_major_minor_version);
  ASSERT_EQ("riscv", header.architecture_name);
  ASSERT_TRUE(header.target_vendor_name.empty());
  ASSERT_TRUE(header.os_name.empty());
  ASSERT_TRUE(header.link_type.empty());
  ASSERT_EQ("rv64", header.cpu_arch_version);
  ASSERT_TRUE(header.target_triple.empty());
  ASSERT_EQ(64, header.address_size);
  ASSERT_EQ(8, header.max_gp_size);
  ASSERT_EQ(0x1000, header.abi_page_size);
  ASSERT_EQ("ld.eld -m elf64lriscv -o sample.elf", header.linker_command_line);
  ASSERT_EQ("elf64lriscv", header.target_emulation);
  ASSERT_TRUE(header.link_launch_directory.empty());
  ASSERT_EQ(1, header.entry_symbol_id);

  ASSERT_EQ(7, mapFile.strings.size());
  ASSERT_TRUE(mapFile.strings[0].empty());
  ASSERT_EQ("text", mapFile.strings[1]);
  ASSERT_EQ("libsample.a", mapFile.strings[2]);
  ASSERT_EQ("member.o", mapFile.strings[3]);
  ASSERT_EQ(".text.part", mapFile.strings[4]);

  ASSERT_EQ(2, mapFile.outputSections.size());
  const auto &output = mapFile.outputSections[1];
  ASSERT_EQ(1, output.output_section_name_id);
  ASSERT_EQ(0x1000, output.virtual_address);
  ASSERT_EQ(0x80, output.output_section_offset);
  ASSERT_EQ(0x2000, output.physical_address);
  ASSERT_EQ(0x10, output.output_section_alignment);
  ASSERT_EQ(0x40, output.output_section_size);
  ASSERT_EQ(1, output.output_section_type);
  ASSERT_EQ(0x6, output.output_section_permissions);
  ASSERT_EQ(BinarySchema::OutputSection::DEFAULT_TYPE,
            output.section_desc_type);
  ASSERT_TRUE(output.has_flag && output.has_lma && output.has_vma);
  ASSERT_TRUE(output.has_alignment && output.has_sub_alignment);
  ASSERT_FALSE(output.has_plugin);
  ASSERT_EQ(BinarySchema::OutputSection::NO_CONSTRAINT, output.constraint);
  ASSERT_TRUE(!output.has_region && !output.has_lma_region);
  ASSERT_TRUE(!output.has_phdrs && !output.has_fill_expr);
  ASSERT_TRUE(output.user_lma == 0 && output.user_vma == 0);
  ASSERT_TRUE(output.user_alignment == 0 && output.sub_alignment == 4);
  ASSERT_TRUE(output.fill_expr == 0 && output.PHDRS.empty());
  ASSERT_TRUE(output.rule_id.empty() && output.output_elf_section_id == 1);
  ASSERT_TRUE(output.entry_size == 0 && output.segment_id.empty());
  ASSERT_TRUE(output.unmatched_count == 0 && output.link_index == 0);
  ASSERT_EQ(0, output.section_info);
  ASSERT_EQ(0, output.memory_region_vma_id);
  ASSERT_EQ(0, output.memory_region_lma_id);

  ASSERT_TRUE(mapFile.segments.empty());
  ASSERT_EQ(1, mapFile.outputSectionPaddings.size());
  const auto &padding = mapFile.outputSectionPaddings[0];
  ASSERT_EQ(0x0, padding.start_offset);
  ASSERT_EQ(0x10, padding.end_offset);
  ASSERT_EQ(0xaa, padding.fill_value);
  ASSERT_EQ(1, padding.output_section_id);
  ASSERT_TRUE(padding.is_alignment);

  ASSERT_EQ(3, mapFile.inputTableRecords.size());
  const auto &archive = mapFile.inputTableRecords[1];
  ASSERT_EQ(0, archive.member_or_object_file_id);
  ASSERT_EQ(2, archive.archive_file_entry_id);
  ASSERT_EQ(0, archive.input_file_size);
  const auto &inputFile = mapFile.inputTableRecords[2];
  ASSERT_EQ(3, inputFile.member_or_object_file_id);
  ASSERT_EQ(2, inputFile.archive_file_entry_id);
  ASSERT_EQ(0, inputFile.input_file_size);

  ASSERT_EQ(2, mapFile.inputSections.size());
  const auto &section = mapFile.inputSections[1];
  ASSERT_EQ(4, section.input_section_id);
  ASSERT_EQ(0x1010, section.virtual_address);
  ASSERT_EQ(0x2010, section.physical_address);
  ASSERT_EQ(0x10, section.section_offset);
  ASSERT_EQ(0x30, section.section_size);
  ASSERT_EQ(2, section.input_file_id);
  ASSERT_EQ(1, section.elf_section_type);
  ASSERT_EQ(0x6, section.elf_section_flag);
  ASSERT_EQ(16, section.section_alignment);
  ASSERT_EQ(0, section.discarded_kind);
  ASSERT_EQ(0, section.section_origin_kind);
  ASSERT_EQ(0, section.entry_size);
  ASSERT_EQ(1, section.output_section_id);
  ASSERT_TRUE(section.link_index == 0 && section.section_info == 0);
  ASSERT_EQ(0, section.linker_script_rule_id);

  ASSERT_EQ(3, mapFile.fragments.size());
  ASSERT_EQ(0, mapFile.fragments[0].fragment_type);
  ASSERT_EQ(0, mapFile.fragments[0].fragment_size);
  ASSERT_EQ(0, mapFile.fragments[0].fragment_owning_section_id);
  ASSERT_EQ(0, mapFile.fragments[1].fragment_type);
  ASSERT_EQ(0x10, mapFile.fragments[1].fragment_size);
  ASSERT_EQ(1, mapFile.fragments[1].fragment_owning_section_id);
  ASSERT_EQ(0x20, mapFile.fragments[2].fragment_size);
  ASSERT_EQ(1, mapFile.fragments[2].fragment_owning_section_id);

  ASSERT_EQ(3, mapFile.resolvedSymbols.size());
  const auto &symbol = mapFile.resolvedSymbols[1];
  ASSERT_EQ("function_one", mapFile.strings[symbol.symbol_name_id]);
  ASSERT_EQ(0x1010, symbol.symbol_value);
  ASSERT_EQ(1, symbol.input_section_id);
  ASSERT_EQ(0, symbol.symbol_size);
  ASSERT_EQ(2, symbol.input_file_id);
  ASSERT_TRUE(!symbol.is_common && !symbol.is_no_type);
  ASSERT_TRUE(!symbol.is_object_type && !symbol.is_function_type);
  ASSERT_TRUE(!symbol.is_section_type && !symbol.is_file_type);

  ASSERT_TRUE(mapFile.commonSymbols.empty());
  ASSERT_TRUE(mapFile.trampolines.empty());

  ASSERT_EQ("SHT_PROGBITS", mapFile.elfTypes.elf_section_types.at(1));
  ASSERT_EQ("SHT_RISCV_ATTRIBUTES",
            mapFile.elfTypes.elf_section_types.at(0x70000003));
  ASSERT_EQ("PT_LOAD", mapFile.elfTypes.elf_segment_types.at(1));
  ASSERT_EQ("SHF_EXECINSTR", mapFile.elfTypes.elf_section_flags.at(4));
  ASSERT_EQ("PF_R", mapFile.elfTypes.elf_segment_flags.at(4));

  ASSERT_EQ(7, converter.informationalMessages().size());
  ASSERT_NE(std::string::npos,
            converter.informationalMessages()[0].find("MapHeader"));
  ASSERT_NE(std::string::npos,
            converter.informationalMessages()[6].find("Trampoline"));
}

TEST_F(TextMapConverter, LongSymbolNamesRemainReadable) {
  constexpr std::size_t tableLimit = BinarySchema::StringTableEntrySize;
  for (const std::size_t length :
       {std::size_t{BinarySchema::DefaultStringSize} + 1, tableLimit,
        tableLimit + 1}) {
    SCOPED_TRACE(length);
    const std::string longName(length, 'f');
    {
      std::ofstream map(textMapPath);
      ASSERT_TRUE(map.good());
      map << "# Output Section and Layout\n"
             ".text\t0x1000\t0x10 # Offset: 0x80, Alignment: 0x4, Flags: "
             "SHF_ALLOC|SHF_EXECINSTR, Type: SHT_PROGBITS\n"
             ".text\t0x1000\t0x10\tmember.o\t"
             "#SHT_PROGBITS,SHF_ALLOC|SHF_EXECINSTR,4\n"
             "\t0x1000\t\t"
          << longName << "\n";
    }

    TextMapToBinaryConverter converter;
    std::string generatedPath;
    std::string error;
    ASSERT_TRUE(converter.convert(textMapPath, generatedPath, error)) << error;

    MapConfig config;
    config.setMapFileName(generatedPath);
    MapData mapData(&config);
    ASSERT_EQ(0, mapData.readBinaryMap()) << "load map with a long symbol name";
    ASSERT_EQ(2, mapData.getResolvedSymbolVector().size());
    const std::string storedName = mapData.getSymbolNameFromID(1);
    EXPECT_EQ(std::min(length, tableLimit), storedName.size());
    EXPECT_EQ(0, longName.compare(0, storedName.size(), storedName));
  }
}

TEST_F(TextMapConverter, HexagonReproducer) {
  TextMapToBinaryConverter converter;
  std::string error;
  BinarySchema::MaxSizes limits{BinarySchema::DefaultStringSize,
                                std::numeric_limits<uint32_t>::max()};
  {
    std::ofstream map(reproducerMapPath);
    ASSERT_TRUE(map.good());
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
  ASSERT_TRUE(
      converter.convert(reproducerMapPath, reproducerOutputPath, error));
  ASSERT_EQ(reproducerBinaryMapPath, reproducerOutputPath);
  BinarySchema::MapFile reproducerMapFile{};
  std::ifstream reproducerInput(reproducerOutputPath, std::ios::binary);
  const auto reproducerState = bitsery::quickDeserialization(
      limits, bitsery::InputStreamAdapter{reproducerInput}, reproducerMapFile);
  ASSERT_EQ(bitsery::ReaderError::NoError, reproducerState.first);
  ASSERT_EQ(3, reproducerMapFile.inputTableRecords.size());
  const auto &reproducerArchive = reproducerMapFile.inputTableRecords[1];
  const auto &reproducerMember = reproducerMapFile.inputTableRecords[2];
  ASSERT_EQ("libsample.a",
            reproducerMapFile.strings[reproducerArchive.archive_file_entry_id]);
  ASSERT_EQ("libsample.a",
            reproducerMapFile.strings[reproducerMember.archive_file_entry_id]);
  ASSERT_EQ(
      "member.o",
      reproducerMapFile.strings[reproducerMember.member_or_object_file_id]);
  ASSERT_EQ(2, reproducerMapFile.inputSections.size());
  ASSERT_EQ("hexagon", reproducerMapFile.header.architecture_name);
  ASSERT_EQ(0x70000003,
            reproducerMapFile.outputSections[1].output_section_type);
  ASSERT_EQ(0x10000006,
            reproducerMapFile.outputSections[1].output_section_permissions);
  ASSERT_EQ(0x70000003, reproducerMapFile.inputSections[1].elf_section_type);
  ASSERT_EQ("SHT_HEXAGON_ATTRIBUTES",
            reproducerMapFile.elfTypes.elf_section_types.at(0x70000003));
  ASSERT_EQ("SHF_HEX_GPREL",
            reproducerMapFile.elfTypes.elf_section_flags.at(0x10000000));
  ASSERT_EQ(2, reproducerMapFile.resolvedSymbols.size());
}

TEST_F(TextMapConverter, LayoutOwnerAbsentFromLoadIsKept) {
  TextMapToBinaryConverter converter;
  std::string error;
  BinarySchema::MaxSizes limits{BinarySchema::DefaultStringSize,
                                std::numeric_limits<uint32_t>::max()};
  {
    std::ofstream map(textMapPath);
    ASSERT_TRUE(map.good());
    map << "# Linker from Test Vendor Version 9.8.7\n"
           "# Linker based on LLVM version: 19.2\n"
           "# CPU Architecture Version: rv64\n"
           "# CommandLine : ld.eld -m elf64lriscv -o sample.elf\n"
           "Linker Script and memory map\n"
           "LOAD other.o\n"
           "Entry point: function_one\n"
           "\n# Output Section and Layout \n"
           "text\t0x1000\t0x40 # Offset: 0x80, LMA: 0x2000, Alignment: "
           "0x10, Flags: SHF_ALLOC|SHF_EXECINSTR, Type: SHT_PROGBITS\n"
           ".text.part\t0x1010\t0x10\tC:\\Program Files (x86)\\libsample.a"
           "(member.o)\t#SHT_PROGBITS,SHF_ALLOC|SHF_EXECINSTR,16\n"
           "\t0x1010\t\tfunction_one\n";
  }

  std::string generatedPath;
  ASSERT_TRUE(converter.convert(textMapPath, generatedPath, error));
  BinarySchema::MapFile mapFile{};
  std::ifstream input(generatedPath, std::ios::binary);
  const auto state = bitsery::quickDeserialization(
      limits, bitsery::InputStreamAdapter{input}, mapFile);
  ASSERT_EQ(bitsery::ReaderError::NoError, state.first);

  // The layout section is kept even though its owner is absent from LOAD,
  // and the parentheses in the archive path do not corrupt the split.
  ASSERT_EQ(2, mapFile.inputSections.size());
  ASSERT_EQ(2, mapFile.resolvedSymbols.size());
  ASSERT_EQ("function_one",
            mapFile.strings[mapFile.resolvedSymbols[1].symbol_name_id]);
  bool foundMember = false;
  for (const auto &record : mapFile.inputTableRecords) {
    if (mapFile.strings[record.member_or_object_file_id] == "member.o") {
      foundMember = true;
      ASSERT_EQ("C:\\Program Files (x86)\\libsample.a",
                mapFile.strings[record.archive_file_entry_id]);
    }
  }
  ASSERT_TRUE(foundMember);
}
