//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CHARTS_OUTPUTSECTIONTOOLBAR_H
#define DM_CHARTS_OUTPUTSECTIONTOOLBAR_H

#include <dm/Charts/MapToolBar.h>

namespace DMFX {

class DMFXWindow;
class OutputSectionWindow;
// Output Sections Tool Bar class.
class OutputSectionToolBar : public MapToolBar {
public:
  OutputSectionToolBar(QWidget *parent, DMFXWindow *window);
  bool prepareToolbar() override;
  MapToolBar *getToolbar() const override;
  bool hasToolbar() const override;
  virtual ~OutputSectionToolBar();

private:
  MapToolBar *tools = nullptr;
  DMFX::OutputSectionWindow *OutputSectionWindow = nullptr;
};

} // Namespace DMFX

#endif // DM_CHARTS_OUTPUTSECTIONTOOLBAR_H
