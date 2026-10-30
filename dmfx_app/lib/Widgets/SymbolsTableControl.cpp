// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include <dm/Widgets/SymbolsTableControl.h>

using namespace DMFX;

SymbolsTableControl::SymbolsTableControl() : MapTableControl() {}

void SymbolsTableControl::emitShowSymbolDetails(uint64_t symbolID) {
  emit showSymbolDetails(symbolID);
}

SymbolsTableControl::~SymbolsTableControl() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SymbolsTableControl\n";
#endif
}

#include <dm/Widgets/moc_SymbolsTableControl.cpp>
