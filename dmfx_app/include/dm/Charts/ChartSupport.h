//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CHARTS_CHARTSUPPORT_H
#define DM_CHARTS_CHARTSUPPORT_H

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace DMFX {

// Utility class for chart data helpers
class ChartSupport {
public:
  static const char *getSummarySectionColor(const std::string &sectionType);
  static const std::string getUnitFromFactor(int Factor = 1);
  static int getSizeFactor(const std::vector<size_t> &Values, int Factor = 1);
  static std::vector<size_t>
  getValuesFromMap(const std::unordered_map<std::string, uint64_t> &map);
};

} // namespace DMFX

#endif // DM_CHARTS_CHARTSUPPORT_H
