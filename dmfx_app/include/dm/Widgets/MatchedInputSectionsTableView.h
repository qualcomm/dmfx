//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_WIDGETS_MATCHEDINPUTSECTIONSTABLEVIEW_H
#define DM_WIDGETS_MATCHEDINPUTSECTIONSTABLEVIEW_H

#include <dm/Config/DMFXContext.h>
#include <dm/Core/MapData.h>
#include <dm/Widgets/MapTableView.h>

#include <QWidget>

namespace DMFX {

class DMFXInfo;
class MapConfig;
class MapData;
class MapOptions;

class MatchedInputSectionsTableView : public QWidget {
  Q_OBJECT

public:
  MatchedInputSectionsTableView(QWidget *parent, const MapConfig *,
                                DMFX::DMFXInfo *, MapOptions *,
                                const DMFX::MapData *);

  bool hasView() const { return true; }
  MatchedInputSectionsTableView *getView() const {
    return const_cast<MatchedInputSectionsTableView *>(this);
  }

  bool isViewPrepared() const { return IsPrepared; }

  bool prepareView(DMFXContext &);

Q_SIGNALS:
  void inputSectionSelected(MapDataTypes::InputSectionIDType inputSectionID);

public Q_SLOTS:
  void showInputSectionsForRule(MapDataTypes::RuleIDType ruleID);
  void handleInputSectionCellClick(int row, int column);

private:
  void populateTable();

  const DMFX::MapData *MapData = nullptr;
  MapOptions *Options = nullptr;
  MapTableView *Table = nullptr;
  bool IsPrepared = false;
  bool HasSelection = false;
  MapDataTypes::RuleIDType SelectedRuleID = 0;
};

} // namespace DMFX

#endif // DM_WIDGETS_MATCHEDINPUTSECTIONSTABLEVIEW_H
