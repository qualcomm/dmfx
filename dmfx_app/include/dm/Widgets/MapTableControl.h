//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_WIDGETS_MAPTABLECONTROL_H
#define DM_WIDGETS_MAPTABLECONTROL_H

#include <QObject>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>

namespace DMFX {

class MapTableControl : public QObject {
  Q_OBJECT
public:
  MapTableControl();
  virtual ~MapTableControl();
};

} // Namespace DMFX

#endif // DM_WIDGETS_MAPTABLECONTROL_H
