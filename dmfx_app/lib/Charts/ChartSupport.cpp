//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#include <algorithm>
#include <dm/Charts/ChartSupport.h>
#include <limits>

using namespace DMFX;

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
