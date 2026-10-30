//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_MAPTABLEWIDGETRADIXITEM_H
#define DM_WIDGETS_MAPTABLEWIDGETRADIXITEM_H

#include <dm/Widgets/MapTableWidgetItem.h>

namespace DMFX {

// Base table radix item class.
// Base used from config.
class MapConfig;
class DMFXInfo;
class MapOptions;
class MapTableWidgetRadixItem : public MapTableWidgetItem {

public:
  MapTableWidgetRadixItem(MapOptions *options, const uint64_t val, const int x,
                          const int y);
  // Overloaded constructor of MapTableWidgetItem to store index in data
  // structures from MapData
  MapTableWidgetRadixItem(MapOptions *options, const uint64_t val, const int x,
                          const int y, const uint64_t id);

  // allow sorting of hex values.
  bool operator<(const QTableWidgetItem &other) const override;

  virtual ~MapTableWidgetRadixItem();

  // Get coordinates.
  int getX() const;
  int getY() const;

private:
  uint64_t Value = 0;
  // Cell coordinates.
  int XCoordinate;
  int YCoordinate;
};

} // Namespace DMFX

#endif // DM_WIDGETS_MAPTABLEWIDGETRADIXITEM_H
