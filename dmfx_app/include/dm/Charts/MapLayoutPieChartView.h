//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CHARTS_MAPLAYOUTPIECHARTVIEW_H
#define DM_CHARTS_MAPLAYOUTPIECHARTVIEW_H

#include <dm/Charts/MapChartView.h>

namespace DMFX {

// Layout Pie Chart View class
class MapLayoutPieChartView : public MapChartView {
  Q_OBJECT

public:
  MapLayoutPieChartView(QChart *chart, QWidget *parent = nullptr);
  virtual ~MapLayoutPieChartView();

protected:
  void mouseDoubleClickEvent(QMouseEvent *E);
};

} // namespace DMFX

#endif // DM_CHARTS_MAPLAYOUTPIECHARTVIEW_H
