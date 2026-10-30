//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_SEARCHABLETABLEVIEW_H
#define DM_WIDGETS_SEARCHABLETABLEVIEW_H

#include <dm/Widgets/MapTableView.h>
#include <vector>

class QWidget;
namespace DMFX {

class SearchableTableView : public MapTableView {
  Q_OBJECT

public:
  SearchableTableView(QWidget *parent, int rows = 0, int columns = 0);
  virtual ~SearchableTableView();

  // Search targets. Multiple options can be chosen for a search.
  typedef enum {
    Section = 0x1,
    Symbol = 0x2,
    Segment = 0x4,
    Rule = 0x8,
    InputFile = 0x10,
    VMA = 0x20,
    LMA = 0x40
  } SearchTarget;

  // Search strategy.
  typedef enum {
    String = 0x0,
    Wildcard = 0x1,
    CompleteString = 0x2
  } SearchStrategy;

  // Search payload.
  struct SearchDesc {
    std::string Name;
    uint64_t StartAddress;
    uint64_t EndAddress;
    uint32_t target;
    SearchStrategy strategy;
    bool operator==(SearchDesc const &rhs) const {
      return this->Name == rhs.Name && this->StartAddress == rhs.StartAddress &&
             this->EndAddress == rhs.EndAddress && this->target == rhs.target &&
             this->strategy == rhs.strategy;
    }
  };

protected:
  SearchDesc PayLoad;

public Q_SLOTS:
  // Perform search. As multiple search targets can be selected, pass a list of
  // params.
  virtual bool doSearch(std::vector<SearchDesc> &list) = 0;
  // Show search results
  virtual void displaySearchResults() = 0;
};

} // Namespace DMFX

#endif // DM_WIDGETS_SEARCHABLETABLEVIEW_H
