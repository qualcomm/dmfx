//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QAction>
#include <QDockWidget>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHash>
#include <QImage>
#include <QMainWindow>
#include <QMessageBox>
#include <QMimeData>
#include <QPointer>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextStream>
#include <QToolBar>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>
#include <dm/Layout/ScratchPad.h>
#include <dm/Layout/ViewHelp.h>
#include <dm/Support/DMFXCapture.h>
#include <functional>
#include <utility>

namespace DMFX {
namespace {

class ScratchPadTextEdit final : public QTextEdit {
public:
  using CapturePastedHandler = std::function<void(const QString &)>;

  ScratchPadTextEdit(QWidget *parent, CapturePastedHandler capturePastedHandler)
      : QTextEdit(parent),
        PastedCaptureHandler(std::move(capturePastedHandler)) {}

protected:
  bool canInsertFromMimeData(const QMimeData *source) const override {
    return (source && source->hasImage()) ||
           QTextEdit::canInsertFromMimeData(source);
  }

  void insertFromMimeData(const QMimeData *source) override {
    if (source && source->hasImage()) {
      const QImage image = qvariant_cast<QImage>(source->imageData());
      const QString capturePath = QString::fromUtf8(
          source->data(DMFXCapture::captureFilePathMimeType()));
      if (!image.isNull() && !capturePath.isEmpty()) {
        const QFileInfo captureInfo(capturePath);
        if (PastedCaptureHandler)
          PastedCaptureHandler(captureInfo.absoluteFilePath());

        const QString absolutePath = captureInfo.absoluteFilePath();
        document()->addResource(QTextDocument::ImageResource,
                                QUrl(absolutePath), image);

        QTextCursor cursor = textCursor();
        if (cursor.hasSelection())
          cursor.removeSelectedText();
        const QString contents = toPlainText();
        const qsizetype position = cursor.position();
        if (position > 0 && contents.at(position - 1) != QLatin1Char('\n'))
          cursor.insertText(QStringLiteral("\n\n"));
        cursor.insertImage(absolutePath);
        if (position < contents.size() &&
            contents.at(position) != QLatin1Char('\n'))
          cursor.insertText(QStringLiteral("\n\n"));
        setTextCursor(cursor);
        return;
      }
      if (!image.isNull()) {
        QTextCursor cursor = textCursor();
        cursor.insertImage(image);
        setTextCursor(cursor);
        return;
      }
    }
    QTextEdit::insertFromMimeData(source);
  }

private:
  CapturePastedHandler PastedCaptureHandler;
};

struct ScratchPadWidgets {
  QPointer<QDockWidget> dock;
  QPointer<QTextEdit> editor;
};

class ScratchPad {
public:
  void ensureForWindow(QMainWindow *window) {
    if (!window)
      return;

    const auto existing = Windows.find(window);
    if (existing != Windows.end() && existing->dock && existing->editor) {
      if (Visible)
        existing->dock->show();
      return;
    }

    auto *dock = new QDockWidget(QObject::tr("ScratchPad"), window);
    dock->setObjectName("ScratchPadDockWidget");
    dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea |
                          Qt::BottomDockWidgetArea);

    auto *container = new QWidget(dock);
    auto *layout = new QVBoxLayout(container);
    layout->setContentsMargins(8, 8, 8, 8);

    auto *editor =
        new ScratchPadTextEdit(container, [this](const QString &capturePath) {
          const QFileInfo captureInfo(capturePath);
          if (!captureInfo.fileName().isEmpty())
            CaptureFiles[captureInfo.fileName()] = capturePath;
        });
    editor->setObjectName("ScratchPadTextEdit");
    editor->setPlaceholderText(QObject::tr("Write markdown notes here..."));

    auto *saveButton = new QPushButton(QObject::tr("Save Markdown"), container);
    saveButton->setObjectName("ScratchPadSaveButton");

    layout->addWidget(editor);
    layout->addWidget(saveButton, 0, Qt::AlignRight);
    auto *helpButton = new QPushButton(QObject::tr("Help"), container);
    helpButton->setObjectName("ScratchPadHelpButton");
    layout->addWidget(helpButton, 0, Qt::AlignRight);
    QObject::connect(helpButton, &QPushButton::clicked, dock, [window]() {
      showViewHelpDialog(window, QObject::tr("Scratchpad"),
                         getViewHelpText(ViewHelpKind::ScratchPad));
    });
    container->setLayout(layout);
    dock->setWidget(container);

    window->addDockWidget(Qt::RightDockWidgetArea, dock);
    dock->hide();

    if (!Text.isEmpty())
      setEditorMarkdown(editor, Text);

    QObject::connect(editor, &QTextEdit::textChanged, dock,
                     [this, editor]() { onEditorTextChanged(editor); });
    QObject::connect(saveButton, &QPushButton::clicked, dock,
                     [this, window]() { saveMarkdownWithDialog(window); });
    QObject::connect(
        dock, &QDockWidget::visibilityChanged, dock,
        [this, dock](bool visible) { onDockVisibilityChanged(dock, visible); });

    QObject::connect(window, &QObject::destroyed, dock,
                     [this, window]() { Windows.remove(window); });
    QObject::connect(dock, &QObject::destroyed, window,
                     [this, window]() { Windows.remove(window); });

    Windows[window] = ScratchPadWidgets{dock, editor};

    if (Visible)
      dock->show();
  }

  void showFromWindow(QMainWindow *window) {
    ensureForWindow(window);
    setVisibleEverywhere(true);

    const auto found = Windows.find(window);
    if (found != Windows.end() && found->dock) {
      found->dock->raise();
      if (found->editor)
        found->editor->setFocus();
    }
  }

  bool saveMarkdown(QMainWindow *window, QString filePath,
                    bool showErrorMessage) {
    if (!window || filePath.isEmpty())
      return false;

    const auto found = Windows.find(window);
    if (found != Windows.end() && found->editor)
      Text = found->editor->toMarkdown();

    if (!filePath.endsWith(QStringLiteral(".md"), Qt::CaseInsensitive))
      filePath += QStringLiteral(".md");

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
      if (showErrorMessage)
        QMessageBox::critical(window, QObject::tr("ScratchPad"),
                              QObject::tr("Unable to save markdown file."));
      return false;
    }

    QTextStream out(&file);
    out << Text;
    return true;
  }

private:
  void addCaptureResources(QTextEdit *editor) const {
    if (!editor)
      return;
    for (auto capture = CaptureFiles.constBegin();
         capture != CaptureFiles.constEnd(); ++capture) {
      const QString absolutePath =
          QFileInfo(capture.value()).absoluteFilePath();
      const QImage image(absolutePath);
      if (!image.isNull())
        editor->document()->addResource(QTextDocument::ImageResource,
                                        QUrl(absolutePath), image);
    }
    editor->document()->markContentsDirty(0,
                                          editor->document()->characterCount());
  }

  void setEditorMarkdown(QTextEdit *editor, const QString &markdown) const {
    if (!editor)
      return;
    editor->setMarkdown(markdown);
    addCaptureResources(editor);
  }

  void onEditorTextChanged(QTextEdit *sourceEditor) {
    if (!sourceEditor || SyncingText)
      return;

    Text = sourceEditor->toMarkdown();
    SyncingText = true;

    for (auto it = Windows.begin(); it != Windows.end(); ++it) {
      QTextEdit *editor = it->editor;
      if (!editor || editor == sourceEditor)
        continue;
      if (editor->toMarkdown() == Text)
        continue;
      const QSignalBlocker blocker(editor);
      setEditorMarkdown(editor, Text);
    }

    SyncingText = false;
  }

  void onDockVisibilityChanged(QDockWidget *, bool visible) {
    if (SyncingVisibility)
      return;
    setVisibleEverywhere(visible);
  }

  void setVisibleEverywhere(bool visible) {
    Visible = visible;
    SyncingVisibility = true;
    for (auto it = Windows.begin(); it != Windows.end(); ++it) {
      QDockWidget *dock = it->dock;
      if (!dock)
        continue;
      if (visible && !dock->isVisible()) {
        dock->show();
        continue;
      }
      if (!visible && dock->isVisible())
        dock->hide();
    }
    SyncingVisibility = false;
  }

  void saveMarkdownWithDialog(QMainWindow *window) {
    if (!window)
      return;

    const QString filePath = QFileDialog::getSaveFileName(
        window, QObject::tr("Save ScratchPad"), QObject::tr("scratchpad.md"),
        QObject::tr("Markdown Files (*.md);;All Files (*)"));
    if (!filePath.isEmpty())
      saveMarkdown(window, filePath, true);
  }

  QHash<QMainWindow *, ScratchPadWidgets> Windows;
  QHash<QString, QString> CaptureFiles;
  QString Text;
  bool Visible = false;
  bool SyncingVisibility = false;
  bool SyncingText = false;
};

ScratchPad &scratchPadInstance() {
  static ScratchPad instance;
  return instance;
}

} // namespace

void ensureScratchPadDock(QMainWindow *window) {
  scratchPadInstance().ensureForWindow(window);
}

void showScratchPadDock(QMainWindow *window) {
  scratchPadInstance().showFromWindow(window);
}

bool saveScratchPadMarkdown(QMainWindow *window, const QString &filePath) {
  return scratchPadInstance().saveMarkdown(window, filePath, false);
}

QAction *addScratchPadToolbarAction(QToolBar *toolbar, QMainWindow *window) {
  if (!toolbar || !window)
    return nullptr;

  ensureScratchPadDock(window);

  QAction *scratchPadAction = toolbar->addAction(QObject::tr("Scratchpad"));
  scratchPadAction->setObjectName("ScratchPadAction");
  QObject::connect(scratchPadAction, &QAction::triggered, window,
                   [window]() { showScratchPadDock(window); });
  DMFXCapture::forWindow(window)->addToolbarAction(toolbar);
  return scratchPadAction;
}

} // namespace DMFX
