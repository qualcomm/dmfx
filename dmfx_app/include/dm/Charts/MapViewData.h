//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_CHARTS_MAPVIEWDATA_H
#define DM_CHARTS_MAPVIEWDATA_H

#include <string>

namespace DMFX {

class MapViewData {
public:
  MapViewData() {}
  virtual ~MapViewData() {}
  virtual bool hasData() const = 0;
};

} // Namespace DMFX

#endif // DM_CHARTS_MAPVIEWDATA_H
