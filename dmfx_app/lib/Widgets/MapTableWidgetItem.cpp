//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>
#include <dm/Widgets/MapTableWidgetItem.h>

using namespace DMFX;

MapTableWidgetItem::MapTableWidgetItem(const QString &text)
    : QTableWidgetItem(text), TableDataID(0) {
  // 0 is to have the null section reference
  setTextAlignment(Qt::AlignCenter);
  setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
}

MapTableWidgetItem::MapTableWidgetItem(const QString &text, const uint64_t id)
    : QTableWidgetItem(text), TableDataID(id) {
  setTextAlignment(Qt::AlignCenter);
  setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
}

MapTableWidgetItem::~MapTableWidgetItem() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying MapTableWidgetItem\n";
#endif
}
