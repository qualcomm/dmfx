//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QString>
#include <dm/Config/MapConfig.h>
#include <dm/Config/MapOptions.h>
#include <dm/Support/MsgHandler.h>
#include <dm/Widgets/MapTableWidgetLocaleItem.h>

using namespace DMFX;

MapTableWidgetLocaleItem::MapTableWidgetLocaleItem(MapOptions *options,
                                                   const uint64_t val,
                                                   const int x, const int y)
    : MapTableWidgetItem((options->useLocale())
                             ? (options->getLocale().toString(val))
                             : QString::number(val)),
      XCoordinate(x), YCoordinate(y) {
  Value = val;
}

MapTableWidgetLocaleItem::MapTableWidgetLocaleItem(MapOptions *options,
                                                   const uint64_t val,
                                                   const int x, const int y,
                                                   const uint64_t id)
    : MapTableWidgetItem((options->useLocale())
                             ? (options->getLocale().toString(val))
                             : QString::number(val),
                         id),
      XCoordinate(x), YCoordinate(y) {
  Value = val;
}

bool MapTableWidgetLocaleItem::operator<(const QTableWidgetItem &other) const {
  auto item = dynamic_cast<const MapTableWidgetLocaleItem *>(&other);
  if (!item) {
    ASSERT(0, "Invalid Table Widget Item");
    return false;
  }
  return Value < (item)->Value;
}

MapTableWidgetLocaleItem::~MapTableWidgetLocaleItem() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying MapTableWidgetLocaleItem\n";
#endif
}

int MapTableWidgetLocaleItem::getX() const { return XCoordinate; }

int MapTableWidgetLocaleItem::getY() const { return YCoordinate; }
