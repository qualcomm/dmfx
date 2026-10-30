//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <algorithm>
#include <dm/Charts/ChartSupport.h>
#include <limits>

using namespace DMFX;

const char *
ChartSupport::getSummarySectionColor(const std::string &sectionType) {
  if (sectionType == "Code")
    return "#75FA61";
  if (sectionType == "Data")
    return "#3282F6";
  if (sectionType == "BSS")
    return "#EE8AF8";
  if (sectionType == "Read Only")
    return "#FFFD55";
  if (sectionType == "No Alloc")
    return "#FF6E81";
  if (sectionType == "Debug")
    return "#808080";
  return "#90a4ae";
}

const std::string ChartSupport::getUnitFromFactor(int Factor) {
  switch (Factor) {
  case 1024:
    return "KB";
  case 1048576:
    return "MB";
  case 1073741824:
    return "GB";
  default:
    return "Bytes";
  }
}

int ChartSupport::getSizeFactor(const std::vector<size_t> &Values, int Factor) {
  if (Values.empty())
    return Factor;
  if (Factor <= 0)
    return 1;
  size_t minimumSize = std::numeric_limits<size_t>::max();
  bool hasNonZeroSize = false;
  for (size_t value : Values) {
    if (!value)
      continue;
    minimumSize = std::min(minimumSize, value);
    hasNonZeroSize = true;
  }
  if (!hasNonZeroSize)
    return Factor;
  while (Factor <= std::numeric_limits<int>::max() / 1024 &&
         minimumSize >= static_cast<size_t>(Factor) * 1024)
    Factor *= 1024;
  return Factor;
}

std::vector<size_t> ChartSupport::getValuesFromMap(
    const std::unordered_map<std::string, uint64_t> &map) {
  std::vector<size_t> vals;
  for (const auto &kv : map)
    vals.push_back(static_cast<size_t>(kv.second));
  return vals;
}
