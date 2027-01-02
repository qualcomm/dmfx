//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include "gtest_support.h"

#include <dm/Core/TextMapToBinaryConverter.h>

#include <bitsery/adapter/stream.h>
#include <bitsery/bitsery.h>

#include <QTemporaryDir>

#include <fstream>
#include <iostream>
#include <limits>
#include <string>

using namespace DMFX;

TEST(GnuMapConverter, ConvertsSectionsSymbolsAndDiagnostics) {
  QTemporaryDir temporaryDirectory;
  ASSERT_TRUE(temporaryDirectory.isValid());
  const std::string gnuMapPath =
      temporaryDirectory.filePath("unit.map").toStdString();
  const std::string gnuBinaryMapPath = gnuMapPath + ".bin";
  const std::string gnuCustomBinaryMapPath =
      temporaryDirectory.filePath("unit.custom").toStdString();

  {
    std::ofstream map(gnuMapPath);
    ASSERT_TRUE(map.good());
    map << "GNU ld (GNU Binutils) 2.42\n"
           "Linker script and memory map\n"
           "\n"
           "LOAD libsample.a(member.o)\n"
           "LOAD sample2.o\n"
           "\n"
           ".text           0x0000000000001000       0x30\n"
           " .text.part     0x0000000000001000       0x10 "
           "libsample.a(member.o)\n"
           "                0x0000000000001000                function_one\n"
           " *fill*         0x0000000000001010       0x4 aa\n"
           " .text.part     0x0000000000001014       0x1c "
           "libsample.a(member.o)\n"
           "                0x0000000000001014                function_two\n"
           "\n"
           ".data           0x0000000000002000       0x8\n"
           " .data.part\n"
           "                0x0000000000002000       0x8 sample2.o\n"
           "                0x0000000000002000                data_symbol\n";
  }

  TextMapToBinaryConverter converter;
  std::string error;
  std::string gnuGeneratedPath;
  ASSERT_TRUE(
      converter.convert(gnuMapPath, gnuGeneratedPath, error,
                        TextMapToBinaryConverter::InputFormat::GnuLdBfdMap));
  ASSERT_EQ(gnuBinaryMapPath, gnuGeneratedPath);
  {
    std::ifstream generated(gnuGeneratedPath, std::ios::binary);
    ASSERT_TRUE(generated.good());
  }

  std::string gnuCustomPath = gnuCustomBinaryMapPath;
  ASSERT_TRUE(
      converter.convert(gnuMapPath, gnuCustomPath, error,
                        TextMapToBinaryConverter::InputFormat::GnuLdBfdMap));
  ASSERT_EQ(gnuCustomBinaryMapPath, gnuCustomPath);
  {
    std::ifstream customGenerated(gnuCustomPath, std::ios::binary);
    ASSERT_TRUE(customGenerated.good());
  }

  BinarySchema::MapFile gnuMapFile{};
  std::ifstream gnuInput(gnuGeneratedPath, std::ios::binary);
  BinarySchema::MaxSizes limits{BinarySchema::DefaultStringSize,
                                std::numeric_limits<uint32_t>::max()};
  const auto gnuState = bitsery::quickDeserialization(
      limits, bitsery::InputStreamAdapter{gnuInput}, gnuMapFile);
  ASSERT_EQ(bitsery::ReaderError::NoError, gnuState.first);

  const auto &gnuHeader = gnuMapFile.header;
  ASSERT_EQ("GNU ld", gnuHeader.vendor_name);
  ASSERT_EQ("(GNU Binutils) 2.42", gnuHeader.version_info);
  ASSERT_TRUE(gnuHeader.map_file_major_minor_version.empty());
  ASSERT_TRUE(gnuHeader.architecture_name.empty());
  ASSERT_EQ(0, gnuHeader.address_size);

  ASSERT_EQ(3, gnuMapFile.outputSections.size());
  const auto &gnuText = gnuMapFile.outputSections[1];
  ASSERT_EQ(".text", gnuMapFile.strings[gnuText.output_section_name_id]);
  ASSERT_EQ(0x1000, gnuText.virtual_address);
  ASSERT_EQ(0x1000, gnuText.output_section_offset);
  ASSERT_EQ(0x30, gnuText.output_section_size);
  ASSERT_EQ(0x1000, gnuText.physical_address);
  ASSERT_TRUE(gnuText.has_vma);
  ASSERT_FALSE(gnuText.has_lma);
  ASSERT_FALSE(gnuText.has_flag);
  ASSERT_EQ(1, gnuText.output_elf_section_id);

  const auto &gnuData = gnuMapFile.outputSections[2];
  ASSERT_EQ(".data", gnuMapFile.strings[gnuData.output_section_name_id]);
  ASSERT_EQ(0x2000, gnuData.virtual_address);
  ASSERT_EQ(0x2000, gnuData.output_section_offset);
  ASSERT_EQ(0x8, gnuData.output_section_size);

  ASSERT_EQ(1, gnuMapFile.outputSectionPaddings.size());
  const auto &gnuPadding = gnuMapFile.outputSectionPaddings[0];
  ASSERT_EQ(0x10, gnuPadding.start_offset);
  ASSERT_EQ(0x14, gnuPadding.end_offset);
  ASSERT_EQ(0xaa, gnuPadding.fill_value);
  ASSERT_EQ(1, gnuPadding.output_section_id);
  ASSERT_FALSE(gnuPadding.is_alignment);

  ASSERT_EQ(4, gnuMapFile.inputTableRecords.size());
  ASSERT_EQ(3, gnuMapFile.inputSections.size());
  const auto &gnuInputSection = gnuMapFile.inputSections[1];
  ASSERT_EQ(".text.part", gnuMapFile.strings[gnuInputSection.input_section_id]);
  ASSERT_EQ(0x1000, gnuInputSection.virtual_address);
  ASSERT_EQ(0x2c, gnuInputSection.section_size);
  ASSERT_EQ(0x0, gnuInputSection.section_offset);
  ASSERT_EQ(1, gnuInputSection.output_section_id);
  ASSERT_EQ(0, gnuInputSection.elf_section_type);
  ASSERT_EQ(0, gnuInputSection.elf_section_flag);
  ASSERT_EQ(0, gnuInputSection.section_alignment);

  ASSERT_EQ(4, gnuMapFile.fragments.size());
  ASSERT_EQ(0x10, gnuMapFile.fragments[1].fragment_size);
  ASSERT_EQ(0x1c, gnuMapFile.fragments[2].fragment_size);
  ASSERT_EQ(0x8, gnuMapFile.fragments[3].fragment_size);

  ASSERT_EQ(4, gnuMapFile.resolvedSymbols.size());
  ASSERT_EQ("function_one",
            gnuMapFile.strings[gnuMapFile.resolvedSymbols[1].symbol_name_id]);
  ASSERT_EQ("function_two",
            gnuMapFile.strings[gnuMapFile.resolvedSymbols[2].symbol_name_id]);
  ASSERT_EQ("data_symbol",
            gnuMapFile.strings[gnuMapFile.resolvedSymbols[3].symbol_name_id]);

  ASSERT_EQ(7, converter.informationalMessages().size());
  ASSERT_NE(std::string::npos,
            converter.informationalMessages()[0].find("GNU ld.bfd maps"));
  ASSERT_NE(std::string::npos,
            converter.informationalMessages()[2].find("OutputSection"));
  ASSERT_NE(std::string::npos,
            converter.informationalMessages()[6].find("Trampoline"));
}

TEST(GnuMapConverter, BareHexNumbersAndDotlessSectionNames) {
  QTemporaryDir temporaryDirectory;
  ASSERT_TRUE(temporaryDirectory.isValid());
  const std::string gnuMapPath =
      temporaryDirectory.filePath("unit.map").toStdString();
  {
    std::ofstream map(gnuMapPath);
    ASSERT_TRUE(map.good());
    map << "GNU ld (GNU Binutils) 2.42\n"
           "Linker script and memory map\n"
           "\n"
           "LOAD sample.o\n"
           "\n"
           "ram 2000 10\n"
           " mysec 2000 10 sample.o\n"
           "                2000 my_symbol\n";
  }

  TextMapToBinaryConverter converter;
  std::string generatedPath;
  std::string error;
  ASSERT_TRUE(converter.convert(gnuMapPath, generatedPath, error,
                                TextMapToBinaryConverter::InputFormat::GnuLdBfdMap));

  BinarySchema::MapFile gnuMapFile{};
  std::ifstream input(generatedPath, std::ios::binary);
  BinarySchema::MaxSizes limits{BinarySchema::DefaultStringSize,
                                std::numeric_limits<uint32_t>::max()};
  const auto state = bitsery::quickDeserialization(
      limits, bitsery::InputStreamAdapter{input}, gnuMapFile);
  ASSERT_EQ(bitsery::ReaderError::NoError, state.first);

  // Dot-less output section name is kept, and bare numeric fields are hex.
  ASSERT_EQ(2, gnuMapFile.outputSections.size());
  const auto &ram = gnuMapFile.outputSections[1];
  ASSERT_EQ("ram", gnuMapFile.strings[ram.output_section_name_id]);
  ASSERT_EQ(0x2000, ram.virtual_address);
  ASSERT_EQ(0x10, ram.output_section_size);

  ASSERT_EQ(2, gnuMapFile.inputSections.size());
  const auto &mysec = gnuMapFile.inputSections[1];
  ASSERT_EQ("mysec", gnuMapFile.strings[mysec.input_section_id]);
  ASSERT_EQ(0x2000, mysec.virtual_address);
  ASSERT_EQ(0x10, mysec.section_size);
  ASSERT_EQ(1, mysec.output_section_id);

  ASSERT_EQ(2, gnuMapFile.resolvedSymbols.size());
  ASSERT_EQ("my_symbol",
            gnuMapFile.strings[gnuMapFile.resolvedSymbols[1].symbol_name_id]);
  ASSERT_EQ(0x2000, gnuMapFile.resolvedSymbols[1].symbol_value);
}
