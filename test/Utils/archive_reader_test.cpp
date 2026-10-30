// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <dm/Core/LLVMArchiveReader.h>
#include <dm/Support/elf.h>

#include <iostream>
#include <string>
#include <vector>

TEST(ArchiveReader, ReadsMembersSectionsAndSymbols) {
  const int argc = DMFXTest::argumentCount();
  char **argv = DMFXTest::arguments();
  if (argc != 2) {
    std::cerr << "usage: " << argv[0] << " <archive-file>\n";
    FAIL() << "Invalid probe arguments";
  }

  std::vector<DMFX::ArchiveMemberInfo> members;
  std::vector<DMFX::ArchiveSectionInfo> sections;
  std::vector<DMFX::ArchiveSymbolInfo> symbols;
  std::string errorMessage;

  EXPECT_TRUE(DMFX::LLVMArchiveReader::readArchive(argv[1], members, sections,
                                                   symbols, errorMessage))
      << "readArchive";
  EXPECT_EQ(static_cast<size_t>(2), members.size()) << "member count";
  if (members.size() == 2) {
    EXPECT_EQ(std::string("alpha.o"), members[0].member_name) << "member[0]";
    EXPECT_EQ(std::string("beta.o"), members[1].member_name) << "member[1]";
  }

  size_t allocSectionCount = 0;
  size_t mainSymbolCount = 0;
  for (const auto &section : sections) {
    if (!section.section_name.empty() &&
        (section.section_flags & SHF_ALLOC) != 0)
      ++allocSectionCount;
  }
  for (const auto &symbol : symbols) {
    if (symbol.symbol_name == "main_symbol")
      ++mainSymbolCount;
  }

  EXPECT_EQ(static_cast<size_t>(8), allocSectionCount)
      << "allocated section count";
  EXPECT_EQ(static_cast<size_t>(2), mainSymbolCount) << "main_symbol count";

  if (testing::Test::HasFailure())
    return;
  std::cout << "Archive reader test passed\n";
}
