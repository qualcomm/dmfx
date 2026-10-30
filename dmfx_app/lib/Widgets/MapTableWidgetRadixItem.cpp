//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#include <QString>
#include <dm/Config/MapConfig.h>
#include <dm/Config/MapOptions.h>
#include <dm/Support/MsgHandler.h>
#include <dm/Widgets/MapTableWidgetRadixItem.h>

using namespace DMFX;

MapTableWidgetRadixItem::MapTableWidgetRadixItem(MapOptions *options,
                                                 const uint64_t val,
                                                 const int x, const int y)
    : MapTableWidgetItem(
          (options->getNumericalBaseForAddress() == 16)
              ? ("0x" +
                 QString::number(val, options->getNumericalBaseForAddress()))
              : QString::number(val, options->getNumericalBaseForAddress())),
      XCoordinate(x), YCoordinate(y) {
  Value = val;
}

MapTableWidgetRadixItem::MapTableWidgetRadixItem(MapOptions *options,
                                                 const uint64_t val,
                                                 const int x, const int y,
                                                 const uint64_t id)
    : MapTableWidgetItem(
          (options->getNumericalBaseForAddress() == 16)
              ? ("0x" +
                 QString::number(val, options->getNumericalBaseForAddress()))
              : QString::number(val, options->getNumericalBaseForAddress()),
          id),
      XCoordinate(x), YCoordinate(y) {
  Value = val;
}

bool MapTableWidgetRadixItem::operator<(const QTableWidgetItem &other) const {
  auto item = dynamic_cast<const MapTableWidgetRadixItem *>(&other);
  if (!item) {
    ASSERT(0, "Invalid Table Widget Item");
    return false;
  }
  return Value < (item)->Value;
}

MapTableWidgetRadixItem::~MapTableWidgetRadixItem() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying MapTableWidgetRadixItem\n";
#endif
}

int MapTableWidgetRadixItem::getX() const { return XCoordinate; }

int MapTableWidgetRadixItem::getY() const { return YCoordinate; }
