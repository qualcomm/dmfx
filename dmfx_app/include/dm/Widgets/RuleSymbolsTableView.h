//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_WIDGETS_RULESYMBOLSTABLEVIEW_H
#define DM_WIDGETS_RULESYMBOLSTABLEVIEW_H

#include <dm/Config/DMFXContext.h>
#include <dm/Core/MapData.h>
#include <dm/Widgets/MapTableView.h>

#include <QWidget>

namespace DMFX {

class DMFXInfo;
class MapConfig;
class MapData;
class MapOptions;

class RuleSymbolsTableView : public QWidget {
  Q_OBJECT

public:
  RuleSymbolsTableView(QWidget *parent, const MapConfig *, DMFX::DMFXInfo *,
                       MapOptions *, const DMFX::MapData *);

  bool hasView() const { return true; }
  RuleSymbolsTableView *getView() const {
    return const_cast<RuleSymbolsTableView *>(this);
  }

  bool isViewPrepared() const { return IsPrepared; }

  bool prepareView(DMFXContext &);

public Q_SLOTS:
  void
  showSymbolsForInputSection(MapDataTypes::InputSectionIDType inputSectionID);

private:
  void populateTable();

  const DMFX::MapData *MapData = nullptr;
  MapOptions *Options = nullptr;
  MapTableView *Table = nullptr;
  bool IsPrepared = false;
  bool HasSelection = false;
  MapDataTypes::InputSectionIDType SelectedInputSectionID = 0;
};

} // namespace DMFX

#endif // DM_WIDGETS_RULESYMBOLSTABLEVIEW_H
