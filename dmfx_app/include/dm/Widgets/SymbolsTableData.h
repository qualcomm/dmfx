#ifndef DM_WIDGETS_SYMBOLSTABLEDATA_H
#define DM_WIDGETS_SYMBOLSTABLEDATA_H

#include <dm/Charts/MapViewData.h>
#include <dm/Core/MapData.h>

#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace DMFX {

class DMFXInfo;
class MapConfig;

class SymbolsTableData : public MapViewData {
public:
  struct Row {
    uint64_t id = 0;
    uint64_t outputSectionID = std::numeric_limits<uint64_t>::max();
    uint64_t inputSectionID = std::numeric_limits<uint64_t>::max();
    std::string name;
    uint64_t size = 0;
    uint64_t value = 0;
    std::string type;
    std::string binding;
    std::string outputSection;
    std::string inputSection;
    std::string inputFile;
    std::string archive;
  };

  SymbolsTableData(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                   const DMFX::MapData *mapData);
  virtual ~SymbolsTableData();

  bool prepareSymbolsData();
  const std::vector<Row> &getRows() const;
  bool hasData() const override;

private:
  void appendMapSymbols();
  void appendELFSymbols();
  void sortRowsBySize();

  const DMFX::MapData *MapData = nullptr;
  std::vector<Row> Rows;
};

} // namespace DMFX

#endif // DM_WIDGETS_SYMBOLSTABLEDATA_H
