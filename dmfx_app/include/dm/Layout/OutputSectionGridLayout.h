//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_OUTPUTSECTIONGRIDLAYOUT_H
#define DM_LAYOUT_OUTPUTSECTIONGRIDLAYOUT_H

#include <QGridLayout>
#include <dm/Widgets/MapTableView.h>
#include <unordered_map>

namespace DMFX {

class MapConfig;
class DMFXInfo;
class MapData;
class MapOptions;
class OutputSectionGridLayout;
class OutputSectionTableView;
class OutputSectionWidget;
class PaddingTableView;
class OutputSectionGridLayout : public QGridLayout {
  Q_OBJECT

public:
  OutputSectionGridLayout(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                          MapOptions *options, const DMFX::MapData *mapData);

  OutputSectionTableView *getOutputSectionView() const;

  OutputSectionWidget *getOutputSectionWidget() const;

  bool hasOutputSectionView() const;

  // Prepare the table views map for the Output Sections
  void prepareOutputSectionGridViewsMap();

  // Fetch the tables map for the layout
  std::unordered_map<MapTableView *, QString> &getOutputSectionGridViewsMap();

  bool hasPaddingTableView() const;

  DMFX::PaddingTableView *getPaddingTableView() const;

  virtual ~OutputSectionGridLayout();

protected:
  OutputSectionWidget *outputSectionWidget = nullptr;
  OutputSectionTableView *outputSectionTableView = nullptr;
  // Stores the pointers to tables for the window along with label
  std::unordered_map<MapTableView *, QString> OutputSectionGridViewsMap;
  DMFX::PaddingTableView *PaddingTableView = nullptr;
};

} // Namespace DMFX

#endif // DM_LAYOUT_OUTPUTSECTIONGRIDLAYOUT_H
