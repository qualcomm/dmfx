//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_EMPTYVIEWNOTICE_H
#define DM_LAYOUT_EMPTYVIEWNOTICE_H

#include <QString>

class QMainWindow;

namespace DMFX {

/// Shows a notification and a status bar message in \p host saying that the
/// view called \p viewName has no data. Both disappear after a few seconds.
void showEmptyViewNotice(QMainWindow *host, const QString &viewName);

/// Deletes \p window and shows the notice in \p host if the view has no data.
/// Returns true if the window was deleted.
template <typename Window>
bool closeEmptyView(QMainWindow *host, Window *window,
                    const QString &viewName) {
  if (window->validateWindow())
    return false;
  delete window;
  showEmptyViewNotice(host, viewName);
  return true;
}

} // namespace DMFX

#endif // DM_LAYOUT_EMPTYVIEWNOTICE_H
