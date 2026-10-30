//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Config/MapConfig.h>
#include <dm/Layout/OutputSectionHelp.h>
#include <dm/Layout/ViewHelp.h>

using namespace DMFX;

OutputSectionHelp::OutputSectionHelp() : Help(Help::Kind::OutputSections) {
  HelpText = getViewHelpText(ViewHelpKind::OutputSections).toStdString();
}

OutputSectionHelp::~OutputSectionHelp() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying OutputSectionHelp\n";
#endif
}

std::string OutputSectionHelp::getHelpText() const { return HelpText; }
