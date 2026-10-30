//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_LINKERSCRIPTHIERARCHYTREEVIEW_H
#define DM_WIDGETS_LINKERSCRIPTHIERARCHYTREEVIEW_H

#include <dm/Config/DMFXContext.h>
#include <dm/Core/MapData.h>

#include <QHash>
#include <QSet>
#include <QStringList>
#include <QTreeWidgetItem>
#include <QWidget>
#include <memory>
#include <unordered_map>

class QTreeWidget;
class QString;

namespace DMFX {

class DMFXInfo;
class MapConfig;
class MapData;

class LinkerScriptHierarchyTreeView : public QWidget {
  Q_OBJECT

public:
  LinkerScriptHierarchyTreeView(QWidget *parent, const MapConfig *,
                                DMFX::DMFXInfo *, const DMFX::MapData *mapData);

  bool hasView() const;
  LinkerScriptHierarchyTreeView *getView() const;
  bool prepareView(DMFXContext &);
  void clearSelection();

  QString dumpTreeForTesting() const;
  bool clickPathForTesting(const QString &path);
  QTreeWidget *getTreeWidgetForTesting() const;

Q_SIGNALS:
  void linkerScriptFileSelected(const QString &filePath,
                                const QString &fileContents);

private:
  enum ItemRole : int {
    FileIDRole = Qt::UserRole,
    FilePathRole,
  };

  void addFileItem(QTreeWidgetItem *item, uint32_t fileID);
  void addFileChildren(QTreeWidgetItem *parent, uint32_t fileID,
                       QSet<uint32_t> &ancestors);
  QString normalizedPath(const QString &path) const;
  uint32_t findIncludedFileID(uint32_t parentFileID,
                              const QString &includePath) const;
  QStringList includedPaths(const DMFX::MapData::LinkerScriptFile &file) const;
  QTreeWidgetItem *findFileItem(QTreeWidgetItem *item,
                                const QString &path) const;
  QTreeWidgetItem *findChild(QTreeWidgetItem *parent,
                             const QString &name) const;
  QTreeWidgetItem *findItemByPath(const QString &path) const;
  void dumpItem(QString &output, QTreeWidgetItem *item, int depth) const;
  void handleItemClicked(QTreeWidgetItem *item, int column);

  const DMFX::MapData *MapData = nullptr;
  QTreeWidget *TreeWidget = nullptr;
  std::unordered_map<uint32_t, const DMFX::MapData::LinkerScriptFile *>
      FileRecords;
  QHash<QString, uint32_t> FileIDsByPath;
};

} // namespace DMFX

#endif // DM_WIDGETS_LINKERSCRIPTHIERARCHYTREEVIEW_H
