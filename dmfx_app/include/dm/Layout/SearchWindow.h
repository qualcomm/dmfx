//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_LAYOUT_SEARCHWINDOW_H
#define DM_LAYOUT_SEARCHWINDOW_H

#include <QMainWindow>
#include <memory>

class QString;

namespace DMFX {

class MapConfig;
class DMFXInfo;
class MapData;
class MapOptions;
class SearchGridLayout;

class SearchWindow : public QMainWindow {
public:
  SearchWindow(const MapConfig *config, DMFX::DMFXInfo *DInfo,
               const DMFX::MapData *mapData, QWidget *parent = nullptr);
  ~SearchWindow() override;

  void prepareWindow();
  void showWindow();
  bool validateWindow() const;
  void applySearch(const QString &pattern, bool useRegex);
  DMFX::SearchGridLayout *getSearchGridLayoutForTesting() const;

private:
  void configure();

  const MapConfig *Config = nullptr;
  const DMFX::MapData *MapData = nullptr;
  std::unique_ptr<MapOptions> Options = nullptr;
  DMFX::SearchGridLayout *SearchGridLayout = nullptr;
  bool SearchWindowInit = false;
};

} // namespace DMFX

#endif // DM_LAYOUT_SEARCHWINDOW_H
