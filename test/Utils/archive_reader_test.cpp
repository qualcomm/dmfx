#include <dm/Core/LLVMArchiveReader.h>
#include <dm/Support/elf.h>

#include <iostream>
#include <string>
#include <vector>

namespace {

int Failures = 0;

void expectTrue(bool condition, const std::string &what) {
  if (condition)
    return;
  std::cerr << "FAIL: " << what << "\n";
  ++Failures;
}

template <typename T, typename U>
void expectEqual(const T &actual, const U &expected, const std::string &what) {
  if (actual == expected)
    return;
  std::cerr << "FAIL: " << what << " expected " << expected << " got " << actual
            << "\n";
  ++Failures;
}

} // namespace

int main(int argc, char **argv) {
  if (argc != 2) {
    std::cerr << "usage: " << argv[0] << " <archive-file>\n";
    return 2;
  }

  std::vector<DMFX::ArchiveMemberInfo> members;
  std::vector<DMFX::ArchiveSectionInfo> sections;
  std::vector<DMFX::ArchiveSymbolInfo> symbols;
  std::string errorMessage;

  expectTrue(DMFX::LLVMArchiveReader::readArchive(argv[1], members, sections,
                                                  symbols, errorMessage),
             "readArchive");
  expectEqual(members.size(), static_cast<size_t>(2), "member count");
  if (members.size() == 2) {
    expectEqual(members[0].member_name, std::string("alpha.o"), "member[0]");
    expectEqual(members[1].member_name, std::string("beta.o"), "member[1]");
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

  expectEqual(allocSectionCount, static_cast<size_t>(8),
              "allocated section count");
  expectEqual(mainSymbolCount, static_cast<size_t>(2), "main_symbol count");

  if (Failures != 0)
    return 1;
  std::cout << "Archive reader test passed\n";
  return 0;
}
