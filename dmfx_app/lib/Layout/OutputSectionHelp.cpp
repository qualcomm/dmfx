//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#include <dm/Config/MapConfig.h>
#include <dm/Layout/OutputSectionHelp.h>

using namespace DMFX;

OutputSectionHelp::OutputSectionHelp() : Help(Help::Kind::OutputSections) {
  HelpText = R"(DMFX - Output Sections!

This page allows analysis of all output sections in the build.

The table lists all the non-zero sized output sections along with its properties.

All of the tabular data can be sorted based on any column. E.g. sorting sections on size
can show the biggest section in the build.

The ELF Type column shows the section type of the row as per ELF specifications.

The Flags column show flags like write, execute, etc. and can be used to classify
the section as Code, Data, Read Only, etc.

Shortcuts:
---------------

Help: F1
)";
}

OutputSectionHelp::~OutputSectionHelp() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying OutputSectionHelp\n";
#endif
}

std::string OutputSectionHelp::getHelpText() const { return HelpText; }
