//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Widgets/SegmentsTableControl.h>

using namespace DMFX;

SegmentsTableControl::SegmentsTableControl() : MapTableControl() {}

void SegmentsTableControl::emitShowSegmentDetails(uint64_t segmentID) {
  emit showSegmentDetails(segmentID);
}

SegmentsTableControl::~SegmentsTableControl() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SegmentsTableControl\n";
#endif
}

#include <dm/Widgets/moc_SegmentsTableControl.cpp>
