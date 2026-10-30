// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef DM_LAYOUT_VIEWHELP_H
#define DM_LAYOUT_VIEWHELP_H

#include <QString>

class QAction;
class QToolBar;
class QWidget;

namespace DMFX {

enum class ViewHelpKind {
  Summary,
  OutputSections,
  InputSections,
  Symbols,
  InputAnalysis,
  Rules,
  Segments,
  LinkerScripts,
  Search,
  Diff,
  ELFDiff,
  ScratchPad,
};

QString getViewHelpText(ViewHelpKind kind);
void showViewHelpDialog(QWidget *window, const QString &title,
                        const QString &text);
QAction *addViewHelpAction(QToolBar *toolbar, QWidget *window,
                           ViewHelpKind kind);

} // namespace DMFX

#endif
