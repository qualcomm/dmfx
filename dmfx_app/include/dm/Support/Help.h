//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_SUPPORT_HELP_H
#define DM_SUPPORT_HELP_H

#include <string>

namespace DMFX {

class Help {
public:
  enum class Kind : int {
    OutputSections,
  };

  explicit Help(Kind) {}
  virtual ~Help() = default;

  virtual std::string getHelpText() const = 0;
};

} // Namespace DMFX

#endif // DM_SUPPORT_HELP_H
