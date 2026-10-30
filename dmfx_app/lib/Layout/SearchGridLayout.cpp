//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QAbstractItemView>
#include <QWidget>
#include <Qt>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Config/MapOptions.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/SearchGridLayout.h>
#include <dm/Support/Util.h>
#include <dm/Widgets/InputSectionsTableView.h>
#include <dm/Widgets/MapTableView.h>
#include <dm/Widgets/OutputSectionTableView.h>
#include <dm/Widgets/SegmentsTableView.h>
#include <dm/Widgets/SymbolsTableView.h>

#include <iostream>

using namespace DMFX;

DMFX::SearchGridLayout::SearchGridLayout(const MapConfig *config,
                                         DMFX::DMFXInfo *DInfo,
                                         MapOptions *options,
                                         const DMFX::MapData *mapData)
    : QGridLayout() {
  SearchWidget = new QWidget();
  SearchWidget->setLayout(this);

  SymbolsView =
      new DMFX::SymbolsTableView(SearchWidget, config, DInfo, options, mapData);
  SymbolsView->prepareView(DMFXContext::defaultContext());

  InputSectionsView = new DMFX::InputSectionsTableView(SearchWidget, config,
                                                       DInfo, options, mapData);
  InputSectionsView->prepareView(DMFXContext::defaultContext());

  OutputSectionsTableView =
      new OutputSectionTableView(SearchWidget, config, DInfo, options, mapData);
  OutputSectionsTableView->prepareView(DMFXContext::defaultContext());

  SegmentsView = new DMFX::SegmentsTableView(SearchWidget, config, DInfo,
                                             options, mapData);
  SegmentsView->prepareView(DMFXContext::defaultContext());

  addWidget(SymbolsView, 0, 0);
  addWidget(InputSectionsView, 0, 1);
  addWidget(OutputSectionsTableView, 1, 0);
  addWidget(SegmentsView, 1, 1);

  setContentsMargins(0, 0, 0, 0);
  setHorizontalSpacing(8);
  setVerticalSpacing(8);
  setColumnStretch(0, 1);
  setColumnStretch(1, 1);
  setRowStretch(0, 1);
  setRowStretch(1, 1);

  applySearch(QString(), false);
}

DMFX::SearchGridLayout::~SearchGridLayout() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SearchGridLayout\n";
#endif
  delete SymbolsView;
  delete InputSectionsView;
  delete OutputSectionsTableView;
  delete SegmentsView;
}

QWidget *DMFX::SearchGridLayout::getSearchWidget() const {
  return SearchWidget;
}

bool DMFX::SearchGridLayout::hasData() const {
  return SymbolsView && InputSectionsView && OutputSectionsTableView &&
         SegmentsView && SymbolsView->hasView() &&
         InputSectionsView->hasView() && OutputSectionsTableView->hasView() &&
         SegmentsView->hasView();
}

MapTableView *DMFX::SearchGridLayout::getSymbolsTableView() const {
  return SymbolsView;
}

MapTableView *DMFX::SearchGridLayout::getInputSectionsTableView() const {
  return InputSectionsView;
}

MapTableView *DMFX::SearchGridLayout::getOutputSectionsTableView() const {
  return OutputSectionsTableView;
}

MapTableView *DMFX::SearchGridLayout::getSegmentsTableView() const {
  return SegmentsView;
}

void DMFX::SearchGridLayout::applyFilterToTable(MapTableView *table,
                                                int nameColumn,
                                                const QString &pattern,
                                                bool useRegex) const {
  if (!table)
    return;

  // One matcher per table pass, not per row. The historical useRegex flag
  // selects wildcard syntax; substring searches remain case-insensitive.
  const Util::PatternMatcher matcher(
      pattern,
      useRegex ? Util::SearchMatchMode::Wildcard
               : Util::SearchMatchMode::Substring,
      useRegex ? Qt::CaseSensitive : Qt::CaseInsensitive);
  for (int row = 0; row < table->rowCount(); ++row) {
    if (pattern.isEmpty()) {
      table->showRow(row);
      continue;
    }

    const auto *tableItem = table->item(row, nameColumn);
    if (!tableItem) {
      table->hideRow(row);
      continue;
    }

    const bool rowMatches = matcher.matches(tableItem->text());
    table->setRowHidden(row, !rowMatches);
  }
}

void DMFX::SearchGridLayout::applySearch(const QString &pattern,
                                         bool useRegex) {
  applyFilterToTable(SymbolsView, 0, pattern, useRegex);
  applyFilterToTable(InputSectionsView, 0, pattern, useRegex);
  applyFilterToTable(OutputSectionsTableView, 0, pattern, useRegex);
  applyFilterToTable(SegmentsView, 0, pattern, useRegex);
}
