//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_PADDINGTABLEVIEW_H
#define DM_WIDGETS_PADDINGTABLEVIEW_H

#include <dm/Config/DMFXContext.h>
#include <dm/Core/MapData.h>
#include <dm/Widgets/MapTableView.h>

#include <QLabel>
#include <QString>
#include <QWidget>
#include <unordered_set>

namespace DMFX {

class DMFXInfo;
class MapConfig;
class MapData;
class MapOptions;

class PaddingTableView : public QWidget {
  Q_OBJECT

public:
  PaddingTableView(QWidget *parent, const MapConfig *, DMFX::DMFXInfo *,
                   MapOptions *, const DMFX::MapData *);

  bool hasView() const { return true; }
  PaddingTableView *getView() const {
    return const_cast<PaddingTableView *>(this);
  }

  bool isViewPrepared() const { return IsPrepared; }

  bool prepareView(DMFXContext &);

public Q_SLOTS:
  void showPaddingsFromOutputSectionIDs(
      const std::unordered_set<MapDataTypes::OutputSectionIDType> &);

private:
  void updateTableForSelection();
  QString getOutputSectionDisplayName(
      MapDataTypes::OutputSectionIDType outputSectionID) const;

  const DMFX::MapData *MapData = nullptr;
  MapOptions *Options = nullptr;
  MapTableView *Table = nullptr;
  QLabel *SummaryLabel = nullptr;
  bool IsPrepared = false;
  std::unordered_set<MapDataTypes::OutputSectionIDType>
      SelectedOutputSectionIDs;
};

} // Namespace DMFX

#endif // DM_WIDGETS_PADDINGTABLEVIEW_H
