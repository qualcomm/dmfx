//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_DIFFGRIDLAYOUT_H
#define DM_LAYOUT_DIFFGRIDLAYOUT_H

#include <QGridLayout>

class QWidget;

namespace DMFX {

class BuildSizeDiffTable;
class DMFXTabWidget;
class MapData;
class SegmentsDiffTable;

class DiffGridLayout : public QGridLayout {
public:
  DiffGridLayout(const DMFX::MapData *oldMapData,
                 const DMFX::MapData *newMapData);

  QWidget *getDiffWidget() const;
  DMFXTabWidget *getTabWidget() const;
  DMFX::BuildSizeDiffTable *getBuildSizeDiffTable() const;
  DMFX::SegmentsDiffTable *getSegmentsDiffTable() const;

  virtual ~DiffGridLayout();

private:
  QWidget *DiffWidget = nullptr;
  DMFXTabWidget *TabWidget = nullptr;
  DMFX::BuildSizeDiffTable *BuildSizeDiffTable = nullptr;
  DMFX::SegmentsDiffTable *SegmentsDiffTable = nullptr;
};

} // Namespace DMFX

#endif // DM_LAYOUT_DIFFGRIDLAYOUT_H
