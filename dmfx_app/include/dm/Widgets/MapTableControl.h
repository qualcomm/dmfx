//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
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
