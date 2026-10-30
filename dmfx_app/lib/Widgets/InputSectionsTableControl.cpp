//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Widgets/InputSectionsTableControl.h>

using namespace DMFX;

InputSectionsTableControl::InputSectionsTableControl() : MapTableControl() {}

void InputSectionsTableControl::emitShowInputSectionDetails(
    uint64_t inputSectionID) {
  emit showInputSectionDetails(inputSectionID);
}

InputSectionsTableControl::~InputSectionsTableControl() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying InputSectionsTableControl\n";
#endif
}

#include <dm/Widgets/moc_InputSectionsTableControl.cpp>
