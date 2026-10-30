//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Widgets/SearchableTableView.h>

using namespace DMFX;

SearchableTableView::SearchableTableView(QWidget *parent, int rows, int columns)
    : MapTableView(parent, rows, columns) {
  PayLoad = {"", 0, 0, 0, SearchableTableView::Wildcard};
}

SearchableTableView::~SearchableTableView() {}

#include <dm/Widgets/moc_SearchableTableView.cpp>
