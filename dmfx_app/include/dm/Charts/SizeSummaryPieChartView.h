//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CHARTS_SIZESUMMARYPIECHARTVIEW_H
#define DM_CHARTS_SIZESUMMARYPIECHARTVIEW_H

#include <QCheckBox>
#include <QLabel>
#include <QPieSlice>
#include <dm/Charts/MapLayoutPieChartView.h>
#include <dm/Charts/MapPieSeries.h>
#include <dm/Charts/MapPieView.h>
#include <dm/Charts/SizeSummaryPieChartControl.h>
#include <dm/Charts/SizeSummaryPieChartData.h>
#include <memory>
#include <string>

namespace DMFX {

class MapConfig;
class DMFXInfo;
class MapData;
class MapOptions;

// Pie chart view showing output section sizes by type
class SizeSummaryPieChartView : public MapPieView {
  Q_OBJECT

public:
  SizeSummaryPieChartView(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                          const DMFX::MapData *mapData, MapOptions *options);
  virtual ~SizeSummaryPieChartView();
  bool prepareView(DMFXContext &DContext) override;
  MapLayoutPieChartView *getView() const override;
  bool verifyView() const override;
  MapPieControl *getControl() const override;
  bool hasView() const override;
  void configure() override;
  MapPieSeries *getSeries() const;

public Q_SLOTS:
  bool refreshView(std::string type) override;
  void showToolTipValue(const QPieSlice *slice, bool state) override;
  void updatePieChart(bool checked);
  void toggleAllCheckBoxes(bool flag);

private:
  void showCheckboxes(MapChartView *chartView, bool checked);
  void updateTotalLabel(double size, const std::string &unit);

  MapOptions *Options = nullptr;
  std::unique_ptr<SizeSummaryPieChartData> chartData;
  std::unique_ptr<SizeSummaryPieChartControl> pieControl;
  MapPieSeries *series = nullptr;
  MapLayoutPieChartView *sizeSummaryPieView = nullptr;
  bool seriesAdded = false;
  int factor = 1;
  std::string unit = "Bytes";

  QCheckBox *dbg = nullptr;
  QCheckBox *code = nullptr;
  QCheckBox *data = nullptr;
  QCheckBox *ro = nullptr;
  QCheckBox *bss = nullptr;
  QCheckBox *noalloc = nullptr;
  QCheckBox *SelectAll = nullptr;
  QLabel *TotalLabel = nullptr;

  bool isDebugVisible = false;
  bool isCodeVisible = true;
  bool isDataVisible = true;
  bool isROVisible = true;
  bool isBSSVisible = true;
  bool isNoAllocVisible = true;
};

} // namespace DMFX

#endif // DM_CHARTS_SIZESUMMARYPIECHARTVIEW_H
