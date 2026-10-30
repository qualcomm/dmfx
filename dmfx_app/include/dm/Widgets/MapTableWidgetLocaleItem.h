//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_MAPTABLEWIDGETLOCALEITEM_H
#define DM_WIDGETS_MAPTABLEWIDGETLOCALEITEM_H

#include <dm/Widgets/MapTableWidgetItem.h>

namespace DMFX {

// Base table item class for locale formatted value.
class MapConfig;
class DMFXInfo;
class MapOptions;
class MapTableWidgetLocaleItem : public MapTableWidgetItem {

public:
  MapTableWidgetLocaleItem(MapOptions *options, const uint64_t val, const int x,
                           const int y);
  // store index of data.
  MapTableWidgetLocaleItem(MapOptions *options, const uint64_t val, const int x,
                           const int y, const uint64_t id);

  // allow sorting of comma seperated values.
  bool operator<(const QTableWidgetItem &other) const override;

  virtual ~MapTableWidgetLocaleItem();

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

#endif // DM_WIDGETS_MAPTABLEWIDGETLOCALEITEM_H
