//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#include <dm/Charts/SizeSummaryPieChartControl.h>

using namespace DMFX;

SizeSummaryPieChartControl::SizeSummaryPieChartControl(QGraphicsItem *parent)
    : MapPieControl(parent) {}

SizeSummaryPieChartControl::~SizeSummaryPieChartControl() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SizeSummaryPieChartControl\n";
#endif
}

void SizeSummaryPieChartControl::emitPieRefresh(const bool checked) {
  emit pieRefresh(checked);
}

void SizeSummaryPieChartControl::handleSliceClicked(const QPieSlice *slice) {
  if (!slice)
    return;

  QString sectionType = slice->property("sectionTypeName").toString().trimmed();
  if (sectionType.isEmpty())
    sectionType = slice->label().section(':', 0, 0).trimmed();
  if (sectionType.isEmpty())
    return;

  emit sectionTypeClicked(sectionType);
}

#include <dm/Charts/moc_SizeSummaryPieChartControl.cpp>
