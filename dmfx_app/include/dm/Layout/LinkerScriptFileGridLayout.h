//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_LINKERSCRIPTFILEGRIDLAYOUT_H
#define DM_LAYOUT_LINKERSCRIPTFILEGRIDLAYOUT_H

#include <QGridLayout>

class QWidget;
class QTextEdit;

namespace DMFX {

class DMFXInfo;
class LinkerScriptHierarchyTreeView;
class MapConfig;
class MapData;

class LinkerScriptFileGridLayout : public QGridLayout {
  Q_OBJECT

public:
  LinkerScriptFileGridLayout(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                             const DMFX::MapData *mapData);
  ~LinkerScriptFileGridLayout() override;

  QWidget *getLinkerScriptFileWidget() const;
  LinkerScriptHierarchyTreeView *getHierarchyTreeView() const;
  QTextEdit *getFileContentsView() const;
  bool hasData() const;

  QString dumpTreeForTesting() const;
  bool clickTreePathForTesting(const QString &path);
  QString displayedContentsForTesting() const;
  bool contentsViewIsReadOnlyForTesting() const;
  int highlightMatches(const QString &pattern, bool useRegex);
  void clearContentHighlights();

private:
  QWidget *LinkerScriptFileWidget = nullptr;
  LinkerScriptHierarchyTreeView *HierarchyTreeView = nullptr;
  QTextEdit *FileContentsView = nullptr;
};

} // namespace DMFX

#endif // DM_LAYOUT_LINKERSCRIPTFILEGRIDLAYOUT_H
