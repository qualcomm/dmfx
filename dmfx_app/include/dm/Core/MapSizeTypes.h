//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CORE_MAPSIZETYPES_H
#define DM_CORE_MAPSIZETYPES_H

#include <cstdint>

namespace DMFX {
// Size types for binary map data.
struct BinaryMapDataSizeTypes {
  typedef uint64_t SymbolIDType;
  typedef uint64_t SymbolNameIDType;
  typedef uint32_t LinkerStatIDType;
  typedef uint32_t LinkerScriptIDType;
  typedef uint32_t LoadSequenceIDType;
  typedef uint64_t CrossReferenceIDType;
  typedef uint32_t TrampolineIDType;
  typedef uint32_t LinkerScriptNavigationIDType;
  typedef uint32_t CommonSymbolIDType;
  typedef uint32_t CommandLineDataIDType;
  typedef uint32_t PaddingIDType;
  typedef uint32_t LoadRegionIDType;
  typedef uint32_t OutputSectionIDType;
  typedef uint32_t InputSectionIDType;
  typedef uint32_t InputFileIDType;
  typedef uint64_t FragmentIDType;
  typedef uint64_t FragmentStringIDType;
  typedef uint64_t LiveEdgeIDType;
  typedef uint32_t MemoryRegionIDType;
  typedef uint32_t LinkerDiagnosticIDType;
  typedef uint64_t StringIDType;
};

} // Namespace DMFX

#endif // DM_CORE_MAPSIZETYPES_H