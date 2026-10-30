//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_RULESGRIDLAYOUT_H
#define DM_LAYOUT_RULESGRIDLAYOUT_H

#include <QGridLayout>

class QWidget;

namespace DMFX {

class DMFXInfo;
class MapConfig;
class MapData;
class MapOptions;
class RulesTableView;
class MatchedInputSectionsTableView;
class RuleSymbolsTableView;

class RulesGridLayout : public QGridLayout {
  Q_OBJECT

public:
  RulesGridLayout(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                  MapOptions *options, const DMFX::MapData *mapData);
  virtual ~RulesGridLayout();

  DMFX::RulesTableView *getRulesTableView() const;
  DMFX::MatchedInputSectionsTableView *getMatchedInputSectionsTableView() const;
  DMFX::RuleSymbolsTableView *getRuleSymbolsTableView() const;
  QWidget *getRulesWidget() const;
  bool hasData() const;

private:
  QWidget *RulesWidget = nullptr;
  DMFX::RulesTableView *RulesTableView = nullptr;
  DMFX::MatchedInputSectionsTableView *MatchedInputSectionsTableView = nullptr;
  DMFX::RuleSymbolsTableView *RuleSymbolsTableView = nullptr;
};

} // namespace DMFX

#endif // DM_LAYOUT_RULESGRIDLAYOUT_H
