//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_WIDGETS_SEGMENTSTABLECONTROL_H
#define DM_WIDGETS_SEGMENTSTABLECONTROL_H

#include <dm/Widgets/MapTableControl.h>

#include <cstdint>

namespace DMFX {

class SegmentsTableControl : public MapTableControl {
  Q_OBJECT
public:
  SegmentsTableControl();
  virtual ~SegmentsTableControl();
  void emitShowSegmentDetails(uint64_t segmentID);

Q_SIGNALS:
  void showSegmentDetails(uint64_t segmentID);
};

} // namespace DMFX

#endif // DM_WIDGETS_SEGMENTSTABLECONTROL_H
