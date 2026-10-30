//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_RULESWINDOW_H
#define DM_LAYOUT_RULESWINDOW_H

#include <QMainWindow>
#include <dm/Config/MapOptions.h>
#include <dm/Layout/RulesGridLayout.h>
#include <memory>

class QLineEdit;
class QPushButton;
class QToolBar;

namespace DMFX {

class DMFXInfo;
class MapConfig;
class MapData;
class RulesTableView;
class MatchedInputSectionsTableView;
class RuleSymbolsTableView;

class RulesWindow : public QMainWindow {
  Q_OBJECT

public:
  RulesWindow(const MapConfig *config, DMFX::DMFXInfo *DInfo,
              const DMFX::MapData *mapData, QWidget *parent = nullptr);
  virtual ~RulesWindow();

  void showWindow();
  bool validateWindow() const;

  DMFX::RulesTableView *getRulesTableViewForTesting() const;
  DMFX::MatchedInputSectionsTableView *
  getMatchedInputSectionsTableViewForTesting() const;
  DMFX::RuleSymbolsTableView *getRuleSymbolsTableViewForTesting() const;

private:
  void configure();
  bool doFilter();
  void resetFilterItems();

  const MapConfig *Config = nullptr;
  const DMFX::MapData *MapData = nullptr;
  std::unique_ptr<MapOptions> Options = nullptr;
  std::unique_ptr<DMFX::RulesGridLayout> RulesGridLayout = nullptr;
  QToolBar *Toolbar = nullptr;
  QLineEdit *FilterInputText = nullptr;
  QPushButton *ResetFilter = nullptr;
};

} // namespace DMFX

#endif // DM_LAYOUT_RULESWINDOW_H
