//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#include <dm/Widgets/SearchableTableView.h>

using namespace DMFX;

SearchableTableView::SearchableTableView(QWidget *parent, int rows, int columns)
    : MapTableView(parent, rows, columns) {
  PayLoad = {"", 0, 0, 0, SearchableTableView::Wildcard};
}

SearchableTableView::~SearchableTableView() {}

#include <dm/Widgets/moc_SearchableTableView.cpp>
