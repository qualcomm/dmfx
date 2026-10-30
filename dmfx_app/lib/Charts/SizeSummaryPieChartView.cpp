//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QBrush>
#include <QCheckBox>
#include <QGraphicsLayout>
#include <QLabel>
#include <QPainter>
#include <QVBoxLayout>
#include <dm/Charts/ChartSupport.h>
#include <dm/Charts/MapPieSeries.h>
#include <dm/Charts/SizeSummaryPieChartView.h>
#include <dm/Config/MapOptions.h>

using namespace DMFX;

SizeSummaryPieChartView::SizeSummaryPieChartView(const MapConfig *config,
                                                 DMFX::DMFXInfo *DInfo,
                                                 const DMFX::MapData *mapData,
                                                 MapOptions *options)
    : MapPieView(), Options(options) {
  chartData = std::make_unique<SizeSummaryPieChartData>(config, DInfo, mapData);
  pieControl = std::make_unique<SizeSummaryPieChartControl>();
  series = new MapPieSeries(this);
  sizeSummaryPieView = new MapLayoutPieChartView(this);
  showCheckboxes(sizeSummaryPieView, false);
  connect(series, &MapPieSeries::hovered, this,
          &SizeSummaryPieChartView::showToolTipValue);
  connect(series, &MapPieSeries::clicked, pieControl.get(),
          &SizeSummaryPieChartControl::handleSliceClicked,
          Qt::UniqueConnection);
}

void SizeSummaryPieChartView::updateTotalLabel(double size,
                                               const std::string &unitStr) {
  if (TotalLabel)
    TotalLabel->setText("Total: " + QString::number(size) + " " +
                        QString::fromStdString(unitStr));
}

void SizeSummaryPieChartView::showCheckboxes(MapChartView *chartView,
                                             bool checked) {
  dbg = new QCheckBox(chartView);
  code = new QCheckBox(chartView);
  data = new QCheckBox(chartView);
  ro = new QCheckBox(chartView);
  bss = new QCheckBox(chartView);
  noalloc = new QCheckBox(chartView);
  SelectAll = new QCheckBox(chartView);

  dbg->setText("Debug");
  dbg->setChecked(checked);
  code->setText("Code");
  code->setChecked(true);
  data->setText("Data");
  data->setChecked(true);
  ro->setText("Read Only");
  ro->setChecked(true);
  bss->setText("BSS");
  bss->setChecked(true);
  noalloc->setText("No Alloc");
  noalloc->setChecked(true);
  SelectAll->setText("Select All");
  SelectAll->setChecked(true);

  TotalLabel = new QLabel(chartView);
  TotalLabel->setObjectName("TotalSizeLabel");

  QWidget *verticalWidget = new QWidget(chartView);
  QVBoxLayout *layout = new QVBoxLayout;
  layout->addWidget(SelectAll);
  layout->addWidget(dbg);
  layout->addWidget(code);
  layout->addWidget(data);
  layout->addWidget(ro);
  layout->addWidget(bss);
  layout->addWidget(noalloc);
  layout->addWidget(TotalLabel);
  verticalWidget->setLayout(layout);

  connect(dbg, SIGNAL(toggled(bool)), pieControl.get(),
          SLOT(emitPieRefresh(bool)));
  connect(code, SIGNAL(toggled(bool)), pieControl.get(),
          SLOT(emitPieRefresh(bool)));
  connect(data, SIGNAL(toggled(bool)), pieControl.get(),
          SLOT(emitPieRefresh(bool)));
  connect(bss, SIGNAL(toggled(bool)), pieControl.get(),
          SLOT(emitPieRefresh(bool)));
  connect(ro, SIGNAL(toggled(bool)), pieControl.get(),
          SLOT(emitPieRefresh(bool)));
  connect(noalloc, SIGNAL(toggled(bool)), pieControl.get(),
          SLOT(emitPieRefresh(bool)));
  connect(pieControl.get(), SIGNAL(pieRefresh(bool)), this,
          SLOT(updatePieChart(bool)));
  connect(SelectAll, SIGNAL(toggled(bool)), this,
          SLOT(toggleAllCheckBoxes(bool)));
}

void SizeSummaryPieChartView::toggleAllCheckBoxes(bool flag) {
  code->setChecked(flag);
  data->setChecked(flag);
  ro->setChecked(flag);
  bss->setChecked(flag);
  noalloc->setChecked(flag);
}

void SizeSummaryPieChartView::updatePieChart(bool checked) {
  if (hasView()) {
    DMFXContext ctx;
    prepareView(ctx);
  }
}

bool SizeSummaryPieChartView::prepareView(DMFXContext &DContext) {
  if (series)
    series->clear();
  isDebugVisible = dbg->isChecked();
  isCodeVisible = code->isChecked();
  isDataVisible = data->isChecked();
  isROVisible = ro->isChecked();
  isBSSVisible = bss->isChecked();
  isNoAllocVisible = noalloc->isChecked();

  factor = ChartSupport::getSizeFactor(
      ChartSupport::getValuesFromMap(chartData->getSizeSummaryData()));
  unit = ChartSupport::getUnitFromFactor(factor);

  setTitle(QString::fromStdString("Size Summary (" + unit + ")"));

  double refreshSize = 0;
  auto mapData = chartData->getSizeSummaryData();
  if (factor > 0) {
    for (const auto &i : mapData) {
      if (!isDebugVisible && i.first == "Debug")
        continue;
      if (!isCodeVisible && i.first == "Code")
        continue;
      if (!isDataVisible && i.first == "Data")
        continue;
      if (!isROVisible && i.first == "Read Only")
        continue;
      if (!isBSSVisible && i.first == "BSS")
        continue;
      if (!isNoAllocVisible && i.first == "No Alloc")
        continue;
      double sliceVal = static_cast<double>(i.second) / factor;
      if (sliceVal > 0) {
        int precision = Options ? Options->getPrecision() : 2;
        series->append(QString::fromStdString(i.first) + ":" +
                           QString::number(sliceVal, 'f', precision),
                       static_cast<qreal>(i.second));
        if (QPieSlice *slice = series->slices().back())
          slice->setProperty("sectionTypeName",
                             QString::fromStdString(i.first));
        refreshSize += sliceVal;
      }
      series->setLabelsVisible(true);
      series->setLabelsPosition(QPieSlice::LabelInsideNormal);
    }
  }
  updateTotalLabel(refreshSize, unit);
  if (!seriesAdded) {
    addSeries(series);
    seriesAdded = true;
  }
  legend()->show();
  configure();
  return true;
}

void SizeSummaryPieChartView::configure() {
  if (sizeSummaryPieView)
    sizeSummaryPieView->setRenderHint(QPainter::Antialiasing);
  if (Options)
    series->setPieSize(Options->getPieSize());
  legend()->setAlignment(Qt::AlignBottom);
  layout()->setContentsMargins(0, 2, 1, 2);
  setBackgroundRoundness(5);
  if (Options) {
    setAnimationOptions(
        static_cast<QChart::AnimationOptions>(Options->getAnimations()));
    setTheme(static_cast<QChart::ChartTheme>(Options->getTheme()));
  }
  for (QPieSlice *slice : series->slices()) {
    slice->setLabelBrush(QBrush(Qt::black));
    slice->setColor(QColor(ChartSupport::getSummarySectionColor(
        slice->property("sectionTypeName").toString().toStdString())));
  }
}

void SizeSummaryPieChartView::showToolTipValue(const QPieSlice *slice,
                                               bool state) {
  if (!state)
    return;
  QStringList parts = slice->label().split(":");
  if (parts.size() >= 2) {
    QString tooltip = "Section Type: " + parts[0] + "\nSize: " + parts[1] +
                      QString::fromStdString(unit);
    setToolTip(tooltip);
  }
}

bool SizeSummaryPieChartView::refreshView(std::string type) { return false; }

MapLayoutPieChartView *SizeSummaryPieChartView::getView() const {
  return sizeSummaryPieView;
}

MapPieSeries *SizeSummaryPieChartView::getSeries() const { return series; }

MapPieControl *SizeSummaryPieChartView::getControl() const {
  return pieControl.get();
}

bool SizeSummaryPieChartView::hasView() const {
  return sizeSummaryPieView != nullptr;
}

bool SizeSummaryPieChartView::verifyView() const {
  if (!sizeSummaryPieView && chartData->hasData())
    return false;
  if (sizeSummaryPieView && !chartData->hasData())
    return false;
  return true;
}

SizeSummaryPieChartView::~SizeSummaryPieChartView() {
  if (series)
    series->clear();
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SizeSummaryPieChartView\n";
#endif
}

#include <dm/Charts/moc_SizeSummaryPieChartView.cpp>
