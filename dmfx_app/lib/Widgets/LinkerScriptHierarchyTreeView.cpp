//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <dm/Core/MapData.h>
#include <dm/Widgets/LinkerScriptHierarchyTreeView.h>
#include <limits>

using namespace DMFX;

LinkerScriptHierarchyTreeView::LinkerScriptHierarchyTreeView(
    QWidget *parent, const MapConfig *, DMFX::DMFXInfo *,
    const DMFX::MapData *mapData)
    : QWidget(parent), MapData(mapData) {
  setObjectName("LinkerScriptHierarchyTreeView");

  auto *layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);

  TreeWidget = new QTreeWidget(this);
  TreeWidget->setObjectName("LinkerScriptFileTree");
  TreeWidget->setHeaderHidden(true);
  TreeWidget->setSelectionMode(QAbstractItemView::SingleSelection);
  layout->addWidget(TreeWidget);

  connect(TreeWidget, &QTreeWidget::itemClicked, this,
          &LinkerScriptHierarchyTreeView::handleItemClicked);
}

bool LinkerScriptHierarchyTreeView::hasView() const {
  return TreeWidget && TreeWidget->topLevelItemCount() > 0;
}

LinkerScriptHierarchyTreeView *LinkerScriptHierarchyTreeView::getView() const {
  return const_cast<LinkerScriptHierarchyTreeView *>(this);
}

bool LinkerScriptHierarchyTreeView::prepareView(DMFXContext &) {
  if (!TreeWidget || !MapData)
    return false;

  TreeWidget->clear();
  FileRecords.clear();
  FileIDsByPath.clear();
  const auto &files = MapData->getLinkerScriptFileVector();
  for (const auto &file : files) {
    FileRecords[file.file_id] = &file;
    FileIDsByPath.insert(normalizedPath(QString::fromStdString(file.file_path)),
                         file.file_id);
  }

  QSet<uint32_t> includedFileIDs;
  for (const auto &file : files) {
    for (const QString &includePath : includedPaths(file)) {
      const uint32_t includedFileID =
          findIncludedFileID(file.file_id, includePath);
      if (FileRecords.find(includedFileID) != FileRecords.end())
        includedFileIDs.insert(includedFileID);
    }
  }

  for (const auto &file : files) {
    if (includedFileIDs.contains(file.file_id))
      continue;
    auto *item = new QTreeWidgetItem(TreeWidget);
    addFileItem(item, file.file_id);
    QSet<uint32_t> ancestors;
    ancestors.insert(file.file_id);
    addFileChildren(item, file.file_id, ancestors);
  }

  if (TreeWidget->topLevelItemCount() == 0) {
    for (const auto &file : files) {
      auto *item = new QTreeWidgetItem(TreeWidget);
      addFileItem(item, file.file_id);
    }
  }
  return true;
}

void LinkerScriptHierarchyTreeView::clearSelection() {
  if (TreeWidget)
    TreeWidget->clearSelection();
}

void LinkerScriptHierarchyTreeView::addFileItem(QTreeWidgetItem *item,
                                                uint32_t fileID) {
  const auto record = FileRecords.find(fileID);
  if (!item || record == FileRecords.end() || !record->second)
    return;

  const QString path = QString::fromStdString(record->second->file_path);
  item->setText(0, QFileInfo(path).fileName());
  item->setToolTip(0, path);
  item->setData(0, FileIDRole, QVariant::fromValue<qulonglong>(fileID));
  item->setData(0, FilePathRole, normalizedPath(path));
}

void LinkerScriptHierarchyTreeView::addFileChildren(QTreeWidgetItem *parent,
                                                    uint32_t fileID,
                                                    QSet<uint32_t> &ancestors) {
  const auto record = FileRecords.find(fileID);
  if (!parent || record == FileRecords.end() || !record->second)
    return;

  for (const QString &includePath : includedPaths(*record->second)) {
    const uint32_t includedFileID = findIncludedFileID(fileID, includePath);
    if (FileRecords.find(includedFileID) == FileRecords.end() ||
        ancestors.contains(includedFileID))
      continue;

    auto *item = new QTreeWidgetItem(parent);
    addFileItem(item, includedFileID);
    ancestors.insert(includedFileID);
    addFileChildren(item, includedFileID, ancestors);
    ancestors.remove(includedFileID);
  }
}

QString
LinkerScriptHierarchyTreeView::normalizedPath(const QString &path) const {
  return QDir::cleanPath(path).replace(QLatin1Char('\\'), QLatin1Char('/'));
}

uint32_t LinkerScriptHierarchyTreeView::findIncludedFileID(
    uint32_t parentFileID, const QString &includePath) const {
  const auto parent = FileRecords.find(parentFileID);
  if (parent == FileRecords.end() || !parent->second)
    return std::numeric_limits<uint32_t>::max();

  QString candidate = includePath.trimmed();
  if (candidate.startsWith(QLatin1Char('<')) &&
      candidate.endsWith(QLatin1Char('>')))
    candidate = candidate.mid(1, candidate.size() - 2);

  const QString parentPath =
      normalizedPath(QString::fromStdString(parent->second->file_path));
  const QString resolvedPath =
      QDir::isAbsolutePath(candidate)
          ? normalizedPath(candidate)
          : normalizedPath(QFileInfo(parentPath).path() + QLatin1Char('/') +
                           candidate);
  const auto exactMatch = FileIDsByPath.constFind(resolvedPath);
  if (exactMatch != FileIDsByPath.constEnd())
    return exactMatch.value();

  const QString candidateName = QFileInfo(candidate).fileName();
  uint32_t matchingID = std::numeric_limits<uint32_t>::max();
  for (const auto &entry : FileRecords) {
    if (QFileInfo(QString::fromStdString(entry.second->file_path)).fileName() !=
        candidateName)
      continue;
    if (matchingID != std::numeric_limits<uint32_t>::max())
      return std::numeric_limits<uint32_t>::max();
    matchingID = entry.first;
  }
  return matchingID;
}

QStringList LinkerScriptHierarchyTreeView::includedPaths(
    const DMFX::MapData::LinkerScriptFile &file) const {
  static const QRegularExpression includeExpression(
      QStringLiteral("^\\s*INCLUDE\\s+(?:\"([^\"]+)\"|'([^']+)'|([^\\s#]+))"),
      QRegularExpression::CaseInsensitiveOption);
  QStringList paths;
  const QStringList lines =
      QString::fromStdString(file.file_contents).split(QLatin1Char('\n'));
  for (const QString &line : lines) {
    const QRegularExpressionMatch match = includeExpression.match(line);
    if (!match.hasMatch())
      continue;
    QString includePath = match.captured(1);
    if (includePath.isEmpty())
      includePath = match.captured(2);
    if (includePath.isEmpty())
      includePath = match.captured(3);
    if (!includePath.isEmpty())
      paths.push_back(includePath);
  }
  return paths;
}

QTreeWidgetItem *
LinkerScriptHierarchyTreeView::findFileItem(QTreeWidgetItem *item,
                                            const QString &path) const {
  if (!item)
    return nullptr;
  if (item->data(0, FilePathRole).toString() == normalizedPath(path))
    return item;
  for (int index = 0; index < item->childCount(); ++index) {
    if (QTreeWidgetItem *match = findFileItem(item->child(index), path))
      return match;
  }
  return nullptr;
}

QTreeWidgetItem *
LinkerScriptHierarchyTreeView::findChild(QTreeWidgetItem *parent,
                                         const QString &name) const {
  const int childCount =
      parent ? parent->childCount() : TreeWidget->topLevelItemCount();
  for (int index = 0; index < childCount; ++index) {
    QTreeWidgetItem *child =
        parent ? parent->child(index) : TreeWidget->topLevelItem(index);
    if (child && child->text(0) == name)
      return child;
  }
  return nullptr;
}

QTreeWidgetItem *
LinkerScriptHierarchyTreeView::findItemByPath(const QString &path) const {
  for (int index = 0; index < TreeWidget->topLevelItemCount(); ++index) {
    if (QTreeWidgetItem *item =
            findFileItem(TreeWidget->topLevelItem(index), path))
      return item;
  }

  const QStringList pathParts =
      path.split(QLatin1Char('/'), Qt::SkipEmptyParts);
  if (pathParts.isEmpty())
    return nullptr;

  QTreeWidgetItem *item = nullptr;
  for (const QString &pathPart : pathParts) {
    item = findChild(item, pathPart);
    if (!item)
      return nullptr;
  }
  return item;
}

void LinkerScriptHierarchyTreeView::dumpItem(QString &output,
                                             QTreeWidgetItem *item,
                                             int depth) const {
  if (!item)
    return;
  output += QString(depth * 2, QLatin1Char(' '));
  output += item->text(0);
  output += QLatin1Char('\n');
  for (int index = 0; index < item->childCount(); ++index)
    dumpItem(output, item->child(index), depth + 1);
}

QString LinkerScriptHierarchyTreeView::dumpTreeForTesting() const {
  QString output;
  if (!TreeWidget)
    return output;
  for (int index = 0; index < TreeWidget->topLevelItemCount(); ++index)
    dumpItem(output, TreeWidget->topLevelItem(index), 0);
  return output;
}

bool LinkerScriptHierarchyTreeView::clickPathForTesting(const QString &path) {
  if (!TreeWidget)
    return false;
  QTreeWidgetItem *item = findItemByPath(path);
  if (!item)
    return false;

  TreeWidget->clearSelection();
  item->setSelected(true);
  TreeWidget->setCurrentItem(item);
  handleItemClicked(item, 0);
  return true;
}

QTreeWidget *LinkerScriptHierarchyTreeView::getTreeWidgetForTesting() const {
  return TreeWidget;
}

void LinkerScriptHierarchyTreeView::handleItemClicked(QTreeWidgetItem *item,
                                                      int) {
  if (!item)
    return;
  const QVariant fileIDValue = item->data(0, FileIDRole);
  if (!fileIDValue.isValid())
    return;

  const uint32_t fileID = fileIDValue.toUInt();
  const auto record = FileRecords.find(fileID);
  if (record == FileRecords.end() || !record->second)
    return;

  const auto *file = record->second;
  emit linkerScriptFileSelected(QString::fromStdString(file->file_path),
                                QString::fromStdString(file->file_contents));
}

#include <dm/Widgets/moc_LinkerScriptHierarchyTreeView.cpp>
