//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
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
