//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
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
