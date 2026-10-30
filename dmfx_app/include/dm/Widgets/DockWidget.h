//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_DOCKWIDGET_H
#define DM_WIDGETS_DOCKWIDGET_H

#include <QDockWidget>

namespace DMFX {

class DockWidget : public QDockWidget {
  Q_OBJECT

public:
  DockWidget();
  virtual ~DockWidget();
};

} // Namespace DMFX

#endif // DM_WIDGETS_DOCKWIDGET_H
