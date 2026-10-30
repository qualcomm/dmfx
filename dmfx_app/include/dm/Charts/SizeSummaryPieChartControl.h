//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CHARTS_SIZESUMMARYPIECHARTCONTROL_H
#define DM_CHARTS_SIZESUMMARYPIECHARTCONTROL_H

#include <QPieSlice>
#include <QString>
#include <dm/Charts/MapPieControl.h>

namespace DMFX {

class SizeSummaryPieChartControl : public MapPieControl {
  Q_OBJECT

public:
  explicit SizeSummaryPieChartControl(QGraphicsItem *parent = nullptr);
  virtual ~SizeSummaryPieChartControl();

signals:
  void pieRefresh(const bool checked);
  void sectionTypeClicked(QString sectionTypeName);

public Q_SLOTS:
  void handleSliceClicked(const QPieSlice *slice) override;
  void emitPieRefresh(const bool checked);
};

} // namespace DMFX

#endif // DM_CHARTS_SIZESUMMARYPIECHARTCONTROL_H
