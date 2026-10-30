//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QColor>
#include <QFile>
#include <QRegularExpression>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QWidget>
#include <dm/Config/DMFXContext.h>
#include <dm/Layout/LinkerScriptFileGridLayout.h>
#include <dm/Widgets/LinkerScriptHierarchyTreeView.h>

using namespace DMFX;

LinkerScriptFileGridLayout::LinkerScriptFileGridLayout(
    const MapConfig *config, DMFX::DMFXInfo *DInfo,
    const DMFX::MapData *mapData)
    : QGridLayout() {
  LinkerScriptFileWidget = new QWidget();
  LinkerScriptFileWidget->setObjectName("LinkerScriptFileWidget");
  LinkerScriptFileWidget->setLayout(this);

  QString darkStyle = QStringLiteral(
      "QWidget#LinkerScriptFileWidget { background-color: #232629; color: "
      "#eff0f1; } QTreeWidget, QTextEdit { background-color: #232629; "
      "border: 1px solid #31363b; color: #eff0f1; "
      "selection-background-color: darkgreen; selection-color: #eff0f1; }");
  QFile styleFile(":/StyleSheets/linker_script_file_dark.qss");
  if (styleFile.open(QFile::ReadOnly))
    darkStyle = QString::fromLatin1(styleFile.readAll().trimmed());
  LinkerScriptFileWidget->setStyleSheet(darkStyle);

  HierarchyTreeView = new LinkerScriptHierarchyTreeView(LinkerScriptFileWidget,
                                                        config, DInfo, mapData);
  HierarchyTreeView->prepareView(DMFXContext::defaultContext());
  addWidget(HierarchyTreeView, 0, 0);

  FileContentsView = new QTextEdit(LinkerScriptFileWidget);
  FileContentsView->setObjectName("LinkerScriptFileContents");
  FileContentsView->setReadOnly(true);
  addWidget(FileContentsView, 0, 1);

  connect(HierarchyTreeView,
          &LinkerScriptHierarchyTreeView::linkerScriptFileSelected, this,
          [this](const QString &path, const QString &contents) {
            FileContentsView->setWindowTitle(path);
            FileContentsView->setPlainText(contents);
            clearContentHighlights();
          });

  setColumnStretch(0, 1);
  setColumnStretch(1, 2);
  setContentsMargins(0, 0, 0, 0);
}

LinkerScriptFileGridLayout::~LinkerScriptFileGridLayout() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying LinkerScriptFileGridLayout\n";
#endif
  delete HierarchyTreeView;
}

QWidget *LinkerScriptFileGridLayout::getLinkerScriptFileWidget() const {
  return LinkerScriptFileWidget;
}

LinkerScriptHierarchyTreeView *
LinkerScriptFileGridLayout::getHierarchyTreeView() const {
  return HierarchyTreeView;
}

QTextEdit *LinkerScriptFileGridLayout::getFileContentsView() const {
  return FileContentsView;
}

bool LinkerScriptFileGridLayout::hasData() const {
  return HierarchyTreeView && HierarchyTreeView->hasView() && FileContentsView;
}

QString LinkerScriptFileGridLayout::dumpTreeForTesting() const {
  return HierarchyTreeView ? HierarchyTreeView->dumpTreeForTesting()
                           : QString();
}

bool LinkerScriptFileGridLayout::clickTreePathForTesting(const QString &path) {
  return HierarchyTreeView && HierarchyTreeView->clickPathForTesting(path);
}

QString LinkerScriptFileGridLayout::displayedContentsForTesting() const {
  return FileContentsView ? FileContentsView->toPlainText() : QString();
}

bool LinkerScriptFileGridLayout::contentsViewIsReadOnlyForTesting() const {
  return FileContentsView && FileContentsView->isReadOnly();
}

int LinkerScriptFileGridLayout::highlightMatches(const QString &pattern,
                                                 bool useRegex) {
  clearContentHighlights();
  if (!FileContentsView || pattern.isEmpty())
    return 0;

  QList<QTextEdit::ExtraSelection> selections;
  auto addSelection = [&selections](const QTextCursor &cursor) {
    QTextEdit::ExtraSelection selection;
    selection.cursor = cursor;
    selection.format.setBackground(QColor(QStringLiteral("#f4d35e")));
    selection.format.setForeground(QColor(QStringLiteral("#1f1f1f")));
    selections.append(selection);
  };

  QTextDocument *document = FileContentsView->document();
  if (useRegex) {
    const QRegularExpression regex = QRegularExpression::fromWildcard(
        pattern, Qt::CaseSensitive,
        QRegularExpression::DefaultWildcardConversion);
    const QString contents = FileContentsView->toPlainText();
    int lineStart = 0;
    while (lineStart <= contents.size()) {
      int lineEnd = contents.indexOf(QLatin1Char('\n'), lineStart);
      if (lineEnd < 0)
        lineEnd = contents.size();

      const QString line = contents.mid(lineStart, lineEnd - lineStart);
      auto matches = regex.globalMatch(line);
      while (matches.hasNext()) {
        const QRegularExpressionMatch match = matches.next();
        if (match.capturedLength() == 0)
          continue;
        QTextCursor cursor(document);
        cursor.setPosition(lineStart + match.capturedStart());
        cursor.setPosition(lineStart + match.capturedEnd(),
                           QTextCursor::KeepAnchor);
        addSelection(cursor);
      }

      if (lineEnd == contents.size())
        break;
      lineStart = lineEnd + 1;
    }
  } else {
    QTextCursor cursor(document);
    while (!(cursor = document->find(pattern, cursor)).isNull())
      addSelection(cursor);
  }

  FileContentsView->setExtraSelections(selections);
  if (!selections.isEmpty()) {
    QTextCursor cursor = selections.constFirst().cursor;
    cursor.setPosition(cursor.selectionStart());
    FileContentsView->setTextCursor(cursor);
    FileContentsView->ensureCursorVisible();
  }
  return selections.size();
}

void LinkerScriptFileGridLayout::clearContentHighlights() {
  if (FileContentsView)
    FileContentsView->setExtraSelections({});
}

#include <dm/Layout/moc_LinkerScriptFileGridLayout.cpp>
