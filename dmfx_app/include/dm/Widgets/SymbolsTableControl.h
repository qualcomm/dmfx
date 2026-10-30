// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef DM_WIDGETS_SYMBOLSTABLECONTROL_H
#define DM_WIDGETS_SYMBOLSTABLECONTROL_H

#include <dm/Widgets/MapTableControl.h>

#include <cstdint>

namespace DMFX {

class SymbolsTableControl : public MapTableControl {
  Q_OBJECT
public:
  SymbolsTableControl();
  virtual ~SymbolsTableControl();
  void emitShowSymbolDetails(uint64_t symbolID);

Q_SIGNALS:
  void showSymbolDetails(uint64_t symbolID);
};

} // namespace DMFX

#endif // DM_WIDGETS_SYMBOLSTABLECONTROL_H
