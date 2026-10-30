// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef DM_LAYOUT_SYMBOLSGRIDLAYOUT_H
#define DM_LAYOUT_SYMBOLSGRIDLAYOUT_H

#include <QGridLayout>
#include <QString>
#include <cstdint>
#include <optional>

class QWidget;

namespace DMFX {

class DMFXInfo;
class MapConfig;
class MapData;
class MapOptions;
class SymbolsTableView;

class SymbolsGridLayout : public QGridLayout {
  Q_OBJECT

public:
  SymbolsGridLayout(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                    MapOptions *options, const DMFX::MapData *mapData);
  SymbolsGridLayout(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                    MapOptions *options, const DMFX::MapData *mapData,
                    std::optional<uint64_t> outputSectionID);
  virtual ~SymbolsGridLayout();

  DMFX::SymbolsTableView *getSymbolsTableView() const;
  QWidget *getSymbolsWidget() const;
  bool hasSymbolsTableView() const;
  bool hasData() const;
  QString dumpSymbolsForTesting() const;

private:
  QWidget *SymbolsWidget = nullptr;
  DMFX::SymbolsTableView *SymbolsView = nullptr;
};

} // namespace DMFX

#endif // DM_LAYOUT_SYMBOLSGRIDLAYOUT_H
