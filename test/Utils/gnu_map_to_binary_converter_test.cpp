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
  const std::string gnuMapPath =
      (temporaryDirectory / "dmfx-converter-unit-gnu.map").string();
  const std::string gnuBinaryMapPath = gnuMapPath + ".bin";
  const std::string gnuCustomBinaryMapPath =
      (temporaryDirectory / "dmfx-converter-unit-gnu.custom").string();

  {
    std::ofstream map(gnuMapPath);
    CHECK_FIELD(map.good());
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
  CHECK_FIELD(
      converter.convert(gnuMapPath, gnuGeneratedPath, error,
                        TextMapToBinaryConverter::InputFormat::GnuLdBfdMap));
  CHECK_FIELD(gnuGeneratedPath == gnuBinaryMapPath);
  {
    std::ifstream generated(gnuGeneratedPath, std::ios::binary);
    CHECK_FIELD(generated.good());
  }

  std::string gnuCustomPath = gnuCustomBinaryMapPath;
  CHECK_FIELD(
      converter.convert(gnuMapPath, gnuCustomPath, error,
                        TextMapToBinaryConverter::InputFormat::GnuLdBfdMap));
  CHECK_FIELD(gnuCustomPath == gnuCustomBinaryMapPath);
  {
    std::ifstream customGenerated(gnuCustomPath, std::ios::binary);
    CHECK_FIELD(customGenerated.good());
  }

  BinarySchema::MapFile gnuMapFile{};
  std::ifstream gnuInput(gnuGeneratedPath, std::ios::binary);
  BinarySchema::MaxSizes limits{BinarySchema::DefaultStringSize,
                                std::numeric_limits<uint32_t>::max()};
  const auto gnuState = bitsery::quickDeserialization(
      limits, bitsery::InputStreamAdapter{gnuInput}, gnuMapFile);
  CHECK_FIELD(gnuState.first == bitsery::ReaderError::NoError);

  const auto &gnuHeader = gnuMapFile.header;
  CHECK_FIELD(gnuHeader.vendor_name == "GNU ld");
  CHECK_FIELD(gnuHeader.version_info == "(GNU Binutils) 2.42");
  CHECK_FIELD(gnuHeader.map_file_major_minor_version.empty());
  CHECK_FIELD(gnuHeader.architecture_name.empty());
  CHECK_FIELD(gnuHeader.address_size == 0);

  CHECK_FIELD(gnuMapFile.outputSections.size() == 3);
  const auto &gnuText = gnuMapFile.outputSections[1];
  CHECK_FIELD(gnuMapFile.strings[gnuText.output_section_name_id] == ".text");
  CHECK_FIELD(gnuText.virtual_address == 0x1000);
  CHECK_FIELD(gnuText.output_section_offset == 0x1000);
  CHECK_FIELD(gnuText.output_section_size == 0x30);
  CHECK_FIELD(gnuText.physical_address == 0x1000);
  CHECK_FIELD(gnuText.has_vma);
  CHECK_FIELD(!gnuText.has_lma);
  CHECK_FIELD(!gnuText.has_flag);
  CHECK_FIELD(gnuText.output_elf_section_id == 1);

  const auto &gnuData = gnuMapFile.outputSections[2];
  CHECK_FIELD(gnuMapFile.strings[gnuData.output_section_name_id] == ".data");
  CHECK_FIELD(gnuData.virtual_address == 0x2000);
  CHECK_FIELD(gnuData.output_section_offset == 0x2000);
  CHECK_FIELD(gnuData.output_section_size == 0x8);

  CHECK_FIELD(gnuMapFile.outputSectionPaddings.size() == 1);
  const auto &gnuPadding = gnuMapFile.outputSectionPaddings[0];
  CHECK_FIELD(gnuPadding.start_offset == 0x10);
  CHECK_FIELD(gnuPadding.end_offset == 0x14);
  CHECK_FIELD(gnuPadding.fill_value == 0xaa);
  CHECK_FIELD(gnuPadding.output_section_id == 1);
  CHECK_FIELD(!gnuPadding.is_alignment);

  CHECK_FIELD(gnuMapFile.inputTableRecords.size() == 4);
  CHECK_FIELD(gnuMapFile.inputSections.size() == 3);
  const auto &gnuInputSection = gnuMapFile.inputSections[1];
  CHECK_FIELD(gnuMapFile.strings[gnuInputSection.input_section_id] ==
              ".text.part");
  CHECK_FIELD(gnuInputSection.virtual_address == 0x1000);
  CHECK_FIELD(gnuInputSection.section_size == 0x2c);
  CHECK_FIELD(gnuInputSection.section_offset == 0x0);
  CHECK_FIELD(gnuInputSection.output_section_id == 1);
  CHECK_FIELD(gnuInputSection.elf_section_type == 0);
  CHECK_FIELD(gnuInputSection.elf_section_flag == 0);
  CHECK_FIELD(gnuInputSection.section_alignment == 0);

  CHECK_FIELD(gnuMapFile.fragments.size() == 4);
  CHECK_FIELD(gnuMapFile.fragments[1].fragment_size == 0x10);
  CHECK_FIELD(gnuMapFile.fragments[2].fragment_size == 0x1c);
  CHECK_FIELD(gnuMapFile.fragments[3].fragment_size == 0x8);

  CHECK_FIELD(gnuMapFile.resolvedSymbols.size() == 4);
  CHECK_FIELD(
      gnuMapFile.strings[gnuMapFile.resolvedSymbols[1].symbol_name_id] ==
      "function_one");
  CHECK_FIELD(
      gnuMapFile.strings[gnuMapFile.resolvedSymbols[2].symbol_name_id] ==
      "function_two");
  CHECK_FIELD(
      gnuMapFile.strings[gnuMapFile.resolvedSymbols[3].symbol_name_id] ==
      "data_symbol");

  CHECK_FIELD(converter.informationalMessages().size() == 7);
  CHECK_FIELD(converter.informationalMessages()[0].find("GNU ld.bfd maps") !=
              std::string::npos);
  CHECK_FIELD(converter.informationalMessages()[2].find("OutputSection") !=
              std::string::npos);
  CHECK_FIELD(converter.informationalMessages()[6].find("Trampoline") !=
              std::string::npos);

  std::remove(gnuMapPath.c_str());
  std::remove(gnuBinaryMapPath.c_str());
  std::remove(gnuCustomBinaryMapPath.c_str());
  return 0;
}
