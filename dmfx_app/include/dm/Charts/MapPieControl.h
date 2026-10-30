//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CHARTS_MAPPIECONTROL_H
#define DM_CHARTS_MAPPIECONTROL_H

#include <QPieSlice>
#include <QtCharts/QChart>

namespace DMFX {

class MapPieControl : public QChart {
  Q_OBJECT

public:
  explicit MapPieControl(QGraphicsItem *parent = nullptr);
  virtual ~MapPieControl();

public Q_SLOTS:
  virtual void handleSliceClicked(const QPieSlice *slice) = 0;
};

} // namespace DMFX

#endif // DM_CHARTS_MAPPIECONTROL_H
