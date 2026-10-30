//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CHARTS_MAPTOOLBAR_H
#define DM_CHARTS_MAPTOOLBAR_H

#include <QAction>
#include <QMenu>
#include <QPointer>
#include <QToolBar>
#include <QToolButton>

namespace DMFX {

class DMFXWindow;
class MapTableView;

class MapToolBar : public QToolBar {
  Q_OBJECT

public:
  MapToolBar(QWidget *parent, DMFXWindow *window, const QString &title)
      : QToolBar(title, parent), Window(window) {
    setIconSize(QSize(32, 32));
  }

  virtual ~MapToolBar() = default;

  virtual bool prepareToolbar() = 0;
  virtual MapToolBar *getToolbar() const = 0;
  virtual bool hasToolbar() const = 0;

  void showClearExcludeIdIcon() {
    if (ClearExclude)
      ClearExclude->setVisible(true);
  }

  void setClearSelectionVisibility(bool visible) {
    if (ClearSelection)
      ClearSelection->setVisible(visible);
  }

  void connectTableView(MapTableView *tableView);

public Q_SLOTS:
  void onHiddenColumnsChanged();

protected:
  void rebuildHiddenColumnsMenu();

  DMFXWindow *Window = nullptr;
  QAction *ClearExclude = nullptr;
  QAction *ClearSelection = nullptr;
  QToolButton *HiddenColumnsBtn = nullptr;
  QAction *HiddenColumnsBtnAction = nullptr;
  QMenu *HiddenColumnsMenu = nullptr;
  QList<QPointer<MapTableView>> TableViews;
};

} // Namespace DMFX

#endif // DM_CHARTS_MAPTOOLBAR_H
