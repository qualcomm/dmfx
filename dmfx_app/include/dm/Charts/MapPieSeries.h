//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_CHARTS_MAPPIESERIES_H
#define DM_CHARTS_MAPPIESERIES_H

#include <QPieSeries>

namespace DMFX {

// Base Pie Series class for all Pie Charts
class MapPieSeries : public QPieSeries {
  Q_OBJECT

public:
  MapPieSeries(QObject *parent = nullptr);
  virtual ~MapPieSeries();
};

} // Namespace DMFX

#endif // DM_CHARTS_MAPPIESERIES_H
