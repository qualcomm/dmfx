//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_INPUTSECTIONGRIDLAYOUT_H
#define DM_LAYOUT_INPUTSECTIONGRIDLAYOUT_H

#include <QGridLayout>

class QWidget;

namespace DMFX {

class DMFXInfo;
class InputSectionsTableView;
class MapConfig;
class MapData;
class MapOptions;

class InputSectionGridLayout : public QGridLayout {
  Q_OBJECT

public:
  InputSectionGridLayout(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                         MapOptions *options, const DMFX::MapData *mapData);
  virtual ~InputSectionGridLayout();

  DMFX::InputSectionsTableView *getInputSectionsTableView() const;
  QWidget *getInputSectionWidget() const;
  bool hasInputSectionsTableView() const;
  bool hasData() const;

private:
  QWidget *InputSectionWidget = nullptr;
  DMFX::InputSectionsTableView *InputSectionsView = nullptr;
};

} // namespace DMFX

#endif // DM_LAYOUT_INPUTSECTIONGRIDLAYOUT_H
