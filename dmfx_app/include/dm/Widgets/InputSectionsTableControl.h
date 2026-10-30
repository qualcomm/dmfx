//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_INPUTSECTIONSTABLECONTROL_H
#define DM_WIDGETS_INPUTSECTIONSTABLECONTROL_H

#include <dm/Widgets/MapTableControl.h>

#include <cstdint>

namespace DMFX {

class InputSectionsTableControl : public MapTableControl {
  Q_OBJECT
public:
  InputSectionsTableControl();
  virtual ~InputSectionsTableControl();
  void emitShowInputSectionDetails(uint64_t inputSectionID);

Q_SIGNALS:
  void showInputSectionDetails(uint64_t inputSectionID);
};

} // namespace DMFX

#endif // DM_WIDGETS_INPUTSECTIONSTABLECONTROL_H
