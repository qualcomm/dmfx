//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_SCRATCHPAD_H
#define DM_LAYOUT_SCRATCHPAD_H

class QAction;
class QMainWindow;
class QString;
class QToolBar;

namespace DMFX {

// Ensure a scratch-pad dock exists for the window and is synchronized with the
// global scratch-pad state.
void ensureScratchPadDock(QMainWindow *window);

// Show scratch-pad across all currently open windows that have the scratch-pad
// integration.
void showScratchPadDock(QMainWindow *window);

// Save the shared scratch-pad to a markdown file.
bool saveScratchPadMarkdown(QMainWindow *window, const QString &filePath);

// Add a toolbar action that shows the shared scratch-pad and ensure the dock
// support is attached to the window.
QAction *addScratchPadToolbarAction(QToolBar *toolbar, QMainWindow *window);

} // namespace DMFX

#endif // DM_LAYOUT_SCRATCHPAD_H
