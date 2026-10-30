// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef DM_HTMLDASHBOARDDATA_H
#define DM_HTMLDASHBOARDDATA_H

#include <QString>
#include <QStringList>
#include <cstdint>
#include <memory>
#include <vector>

namespace DMFX {
class MapData;
class MapConfig;
class DMFXInfo;

// Owns display values only: workers never access widgets, MapData, or lazy
// caches.
class HTMLDashboardData {
public:
  struct Cell {
    QString text;
    QString tooltip;
    uint64_t number = 0;
  };
  struct Row {
    std::vector<Cell> cells;
    QString inputPaths;
  };
  struct Table {
    QString title;
    QStringList headers;
    std::vector<Row> rows;
    bool inputPaths = false;
    bool drilldown = false;
    bool hideWhenEmpty = false;
  };
  struct Block {
    QString before;
    // Search shares the source-page tables instead of preparing duplicate rows.
    std::shared_ptr<const Table> table;
    QString after;
  };
  struct Page {
    QString filename;
    QString title;
    std::vector<Block> blocks;
  };

  HTMLDashboardData(const MapConfig &config, DMFXInfo &info,
                    const MapData &data);
  std::vector<Page> takePages();

private:
  std::vector<Page> Pages;
};

} // namespace DMFX
#endif
