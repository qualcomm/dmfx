//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_WIDGETS_SEGMENTSDIFFTABLE_H
#define DM_WIDGETS_SEGMENTSDIFFTABLE_H

#include <QWidget>

#include <dm/Widgets/MapTableView.h>
#include <dm/Widgets/SegmentsDiffTableData.h>

#include <memory>

namespace DMFX {

class MapData;

class SegmentsDiffTable : public QWidget {
public:
  SegmentsDiffTable(const DMFX::MapData *oldMapData,
                    const DMFX::MapData *newMapData, QWidget *parent = nullptr);
  virtual ~SegmentsDiffTable();

  void refresh();

private:
  std::unique_ptr<SegmentsDiffTableData> TableData = nullptr;
  MapTableView *Table = nullptr;
};

} // Namespace DMFX

#endif // DM_WIDGETS_SEGMENTSDIFFTABLE_H
