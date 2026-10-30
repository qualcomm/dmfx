//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CHARTS_SUMMARYTOOLBAR_H
#define DM_CHARTS_SUMMARYTOOLBAR_H

#include <QAction>
#include <QToolBar>
#include <vector>

class QCheckBox;
class QLineEdit;
class QPushButton;

namespace DMFX {

class SummaryWindow;
class DMFXAppPlugin;

// Toolbar for the Summary window
class SummaryToolBar : public QToolBar {
public:
  SummaryToolBar(DMFX::SummaryWindow *window, QWidget *parent);
  virtual ~SummaryToolBar();

  void prepareToolbar(QAction *toggleInfoAction,
                      const std::vector<DMFXAppPlugin *> &customPlugins);

private:
  DMFX::SummaryWindow *Window = nullptr;
  QLineEdit *SearchInput = nullptr;
  QCheckBox *RegexCheckbox = nullptr;
  QPushButton *SearchButton = nullptr;
};

} // namespace DMFX

#endif // DM_CHARTS_SUMMARYTOOLBAR_H
