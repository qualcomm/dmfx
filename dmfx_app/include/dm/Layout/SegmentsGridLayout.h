//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_LAYOUT_SEGMENTSGRIDLAYOUT_H
#define DM_LAYOUT_SEGMENTSGRIDLAYOUT_H

#include <QGridLayout>

class QWidget;

namespace DMFX {

class DMFXInfo;
class MapConfig;
class MapData;
class MapOptions;
class SegmentsTableView;

class SegmentsGridLayout : public QGridLayout {
  Q_OBJECT

public:
  SegmentsGridLayout(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                     MapOptions *options, const DMFX::MapData *mapData);
  virtual ~SegmentsGridLayout();

  DMFX::SegmentsTableView *getSegmentsTableView() const;
  QWidget *getSegmentsWidget() const;
  bool hasSegmentsTableView() const;
  bool hasData() const;

private:
  QWidget *SegmentsWidget = nullptr;
  DMFX::SegmentsTableView *SegmentsView = nullptr;
};

} // namespace DMFX

#endif // DM_LAYOUT_SEGMENTSGRIDLAYOUT_H
