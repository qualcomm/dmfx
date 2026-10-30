//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_CHARTS_MAPCHARTVIEW_H
#define DM_CHARTS_MAPCHARTVIEW_H

#include <QtCharts/QChartView>

namespace DMFX {

// Base Chart View class for all Charts
class MapChartView : public QChartView {
  Q_OBJECT

public:
  MapChartView(QChart *chart, QWidget *parent = nullptr);
  virtual ~MapChartView();
};

} // namespace DMFX

#endif // DM_CHARTS_MAPCHARTVIEW_H
