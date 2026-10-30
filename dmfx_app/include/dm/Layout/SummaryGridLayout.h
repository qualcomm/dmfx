//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_SUMMARYGRIDLAYOUT_H
#define DM_LAYOUT_SUMMARYGRIDLAYOUT_H

#include <QGridLayout>
#include <QWidget>

namespace DMFX {

class MapConfig;
class DMFXInfo;
class MapData;
class MapOptions;
class SizeSummaryPieChartView;
class MapInfoTableView;

// Grid layout for the Summary window
class SummaryGridLayout : public QGridLayout {
  Q_OBJECT

public:
  SummaryGridLayout(const MapConfig *config, DMFXInfo *DInfo,
                    MapOptions *options, const MapData *mapData);
  virtual ~SummaryGridLayout();

  SizeSummaryPieChartView *getSizeSummaryPieChartView() const;
  MapInfoTableView *getMapInfoTableView() const;
  QWidget *getCentralWidget() const;

private:
  QWidget *centralWidget = nullptr;
  SizeSummaryPieChartView *sizeSummaryPieChartView = nullptr;
  MapInfoTableView *mapInfoTableView = nullptr;
};

} // namespace DMFX

#endif // DM_LAYOUT_SUMMARYGRIDLAYOUT_H
