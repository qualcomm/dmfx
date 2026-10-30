//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_OUTPUTSECTIONSHELP_H
#define DM_LAYOUT_OUTPUTSECTIONSHELP_H

#include <dm/Support/Help.h>

namespace DMFX {

class OutputSectionHelp : public Help {
public:
  OutputSectionHelp();
  std::string getHelpText() const override;
  virtual ~OutputSectionHelp();

protected:
  std::string HelpText;
};

} // Namespace DMFX

#endif // DM_LAYOUT_OUTPUTSECTIONSHELP_H
