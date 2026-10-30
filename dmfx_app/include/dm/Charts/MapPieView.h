//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CHARTS_MAPPIEVIEW_H
#define DM_CHARTS_MAPPIEVIEW_H

#include <QtCharts/QAbstractSeries>
#include <QtCharts/QChart>
#include <QtCharts/QPieSlice>
#include <dm/Charts/MapChartView.h>
#include <dm/Config/DMFXContext.h>

namespace DMFX {

class MapPieControl;

// Abstract base class for all Pie Chart views
class MapPieView : public QChart {
  Q_OBJECT

public:
  MapPieView();
  virtual bool prepareView(DMFXContext &) = 0;
  virtual MapChartView *getView() const = 0;
  virtual bool verifyView() const = 0;
  virtual MapPieControl *getControl() const = 0;
  virtual ~MapPieView();
  virtual bool hasView() const = 0;
  virtual void configure() = 0;

signals:
  void setWaitState();
  void setIdleState();

public Q_SLOTS:
  virtual bool refreshView(std::string type) = 0;
  virtual void showToolTipValue(const QPieSlice *slice, bool state) = 0;
};

} // namespace DMFX

#endif // DM_CHARTS_MAPPIEVIEW_H
