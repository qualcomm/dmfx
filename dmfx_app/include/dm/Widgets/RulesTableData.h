// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef DM_WIDGETS_RULESTABLEDATA_H
#define DM_WIDGETS_RULESTABLEDATA_H

#include <QString>
#include <cstdint>
#include <vector>

namespace DMFX {
class MapData;

class RulesTableData {
public:
  struct Row {
    uint64_t id;
    QString outputSection;
    QString rule;
    QString tooltip;
    uint64_t matchedSections;
  };

  explicit RulesTableData(const MapData &data);
  const std::vector<Row> &getRows() const;

private:
  std::vector<Row> Rows;
};
} // namespace DMFX

#endif
