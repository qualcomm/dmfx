//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QWidget>
#include <dm/Config/DMFXContext.h>
#include <dm/Layout/RulesGridLayout.h>
#include <dm/Widgets/MatchedInputSectionsTableView.h>
#include <dm/Widgets/RuleSymbolsTableView.h>
#include <dm/Widgets/RulesTableView.h>
#include <iostream>

using namespace DMFX;

DMFX::RulesGridLayout::RulesGridLayout(const MapConfig *config,
                                       DMFX::DMFXInfo *DInfo,
                                       MapOptions *options,
                                       const DMFX::MapData *mapData)
    : QGridLayout() {
  RulesWidget = new QWidget();
  RulesWidget->setLayout(this);

  RulesTableView =
      new DMFX::RulesTableView(RulesWidget, config, DInfo, options, mapData);
  RulesTableView->prepareView(DMFXContext::defaultContext());
  addWidget(RulesTableView, 0, 0);

  MatchedInputSectionsTableView = new DMFX::MatchedInputSectionsTableView(
      RulesWidget, config, DInfo, options, mapData);
  MatchedInputSectionsTableView->prepareView(DMFXContext::defaultContext());
  addWidget(MatchedInputSectionsTableView, 0, 1);

  RuleSymbolsTableView = new DMFX::RuleSymbolsTableView(
      RulesWidget, config, DInfo, options, mapData);
  RuleSymbolsTableView->prepareView(DMFXContext::defaultContext());
  addWidget(RuleSymbolsTableView, 0, 2);

  connect(RulesTableView, &DMFX::RulesTableView::ruleSelected,
          MatchedInputSectionsTableView,
          &DMFX::MatchedInputSectionsTableView::showInputSectionsForRule,
          Qt::UniqueConnection);
  connect(MatchedInputSectionsTableView,
          &DMFX::MatchedInputSectionsTableView::inputSectionSelected,
          RuleSymbolsTableView,
          &DMFX::RuleSymbolsTableView::showSymbolsForInputSection,
          Qt::UniqueConnection);

  setContentsMargins(0, 0, 0, 0);
}

DMFX::RulesGridLayout::~RulesGridLayout() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying RulesGridLayout\n";
#endif
  delete RulesTableView;
  delete MatchedInputSectionsTableView;
  delete RuleSymbolsTableView;
}

DMFX::RulesTableView *DMFX::RulesGridLayout::getRulesTableView() const {
  return RulesTableView ? RulesTableView->getView() : nullptr;
}

DMFX::MatchedInputSectionsTableView *
DMFX::RulesGridLayout::getMatchedInputSectionsTableView() const {
  return MatchedInputSectionsTableView
             ? MatchedInputSectionsTableView->getView()
             : nullptr;
}

DMFX::RuleSymbolsTableView *
DMFX::RulesGridLayout::getRuleSymbolsTableView() const {
  return RuleSymbolsTableView ? RuleSymbolsTableView->getView() : nullptr;
}

QWidget *DMFX::RulesGridLayout::getRulesWidget() const { return RulesWidget; }

bool DMFX::RulesGridLayout::hasData() const {
  return RulesTableView && RulesTableView->hasView();
}

#include <dm/Layout/moc_RulesGridLayout.cpp>
