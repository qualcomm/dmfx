//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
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
