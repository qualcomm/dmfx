//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_RULESTABLEVIEW_H
#define DM_WIDGETS_RULESTABLEVIEW_H

#include <dm/Config/DMFXContext.h>
#include <dm/Core/MapData.h>
#include <dm/Widgets/MapTableView.h>

#include <QWidget>

namespace DMFX {

class DMFXInfo;
class MapConfig;
class MapData;
class MapOptions;

class RulesTableView : public QWidget {
  Q_OBJECT

public:
  RulesTableView(QWidget *parent, const MapConfig *, DMFX::DMFXInfo *,
                 MapOptions *, const DMFX::MapData *);

  bool hasView() const { return Table && Table->rowCount() > 0; }
  RulesTableView *getView() const { return const_cast<RulesTableView *>(this); }

  bool isViewPrepared() const { return IsPrepared; }

  bool prepareView(DMFXContext &);

  bool filterRules(const QString &pattern);
  void resetRulesFilter();

Q_SIGNALS:
  void ruleSelected(MapDataTypes::RuleIDType ruleID);

public Q_SLOTS:
  void handleRuleCellClick(int row, int column);

private:
  const DMFX::MapData *MapData = nullptr;
  MapOptions *Options = nullptr;
  MapTableView *Table = nullptr;
  bool IsPrepared = false;
};

} // namespace DMFX

#endif // DM_WIDGETS_RULESTABLEVIEW_H
