//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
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
