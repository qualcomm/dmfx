//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_SEARCHGRIDLAYOUT_H
#define DM_LAYOUT_SEARCHGRIDLAYOUT_H

#include <QGridLayout>

class QString;
class QWidget;

namespace DMFX {

class DMFXInfo;
class MapConfig;
class MapData;
class MapOptions;
class MapTableView;
class InputSectionsTableView;
class OutputSectionTableView;
class SegmentsTableView;
class SymbolsTableView;

class SearchGridLayout : public QGridLayout {
public:
  SearchGridLayout(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                   MapOptions *options, const DMFX::MapData *mapData);
  ~SearchGridLayout() override;

  QWidget *getSearchWidget() const;
  bool hasData() const;
  void applySearch(const QString &pattern, bool useRegex);

  MapTableView *getSymbolsTableView() const;
  MapTableView *getInputSectionsTableView() const;
  MapTableView *getOutputSectionsTableView() const;
  MapTableView *getSegmentsTableView() const;

private:
  void applyFilterToTable(MapTableView *table, int nameColumn,
                          const QString &pattern, bool useRegex) const;

  QWidget *SearchWidget = nullptr;
  DMFX::SymbolsTableView *SymbolsView = nullptr;
  DMFX::InputSectionsTableView *InputSectionsView = nullptr;
  OutputSectionTableView *OutputSectionsTableView = nullptr;
  DMFX::SegmentsTableView *SegmentsView = nullptr;
};

} // namespace DMFX

#endif // DM_LAYOUT_SEARCHGRIDLAYOUT_H
