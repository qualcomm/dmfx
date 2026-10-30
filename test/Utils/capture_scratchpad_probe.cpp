// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QApplication>
#include <QClipboard>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QMainWindow>
#include <QMimeData>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextFragment>
#include <QTextImageFormat>
#include <QUrl>
#include <dm/Layout/ScratchPad.h>
#include <dm/Support/DMFXCapture.h>

#include <iostream>
#include <string>

TEST(CaptureScratchpad, SavesCapturesAndExportsMarkdown) {
  QTemporaryDir inputDirectory;
  QTemporaryDir markdownDirectory;
  EXPECT_TRUE(inputDirectory.isValid()) << "create capture input directory";
  EXPECT_TRUE(markdownDirectory.isValid()) << "create markdown directory";

  const QString inputPath = inputDirectory.filePath("sample.map.bin");
  QFile inputFile(inputPath);
  EXPECT_TRUE(inputFile.open(QIODevice::WriteOnly)) << "create input map file";
  inputFile.close();

  QMainWindow window;
  window.setWindowTitle(QStringLiteral("sample.map.bin  -  Output Sections"));
  DMFX::ensureScratchPadDock(&window);

  DMFX::DMFXCapture *capture = DMFX::DMFXCapture::forWindow(&window);
  capture->setInputFilePath(inputPath);

  QImage image(24, 16, QImage::Format_ARGB32);
  image.fill(QColor(QStringLiteral("#336699")));
  const QString capturePath = capture->completeCapture(image);
  const QFileInfo captureInfo(capturePath);

  EXPECT_FALSE(capturePath.isEmpty()) << "capture image is saved";
  EXPECT_TRUE(captureInfo.exists()) << "saved capture file exists";
  EXPECT_EQ(inputDirectory.path(), captureInfo.absolutePath())
      << "capture is saved beside the input file";
  EXPECT_TRUE(captureInfo.fileName().startsWith(QStringLiteral("capture_")))
      << "capture filename has capture prefix";
  EXPECT_TRUE(captureInfo.fileName().endsWith(
      QStringLiteral("_sample.map.bin_Output_Sections_DMFXV1.png")))
      << "capture filename contains input and view names";

  const QMimeData *mimeData = QApplication::clipboard()->mimeData();
  EXPECT_TRUE(mimeData && mimeData->hasImage())
      << "capture image is copied to clipboard";
  EXPECT_TRUE(mimeData &&
              QString::fromUtf8(mimeData->data(
                  DMFX::DMFXCapture::captureFilePathMimeType())) == capturePath)
      << "clipboard records saved capture path";

  auto *editor =
      window.findChild<QTextEdit *>(QStringLiteral("ScratchPadTextEdit"));
  EXPECT_NE(nullptr, editor) << "find Scratchpad editor";
  if (editor) {
    editor->setPlainText(QStringLiteral("Capture notes"));
    QTextCursor cursor = editor->textCursor();
    cursor.movePosition(QTextCursor::End);
    editor->setTextCursor(cursor);
    editor->paste();
  }
  QApplication::processEvents();

  bool hasRenderedCapture = false;
  if (editor) {
    for (QTextBlock block = editor->document()->begin(); block.isValid();
         block = block.next()) {
      for (auto fragment = block.begin(); !fragment.atEnd(); ++fragment) {
        const QTextFragment textFragment = fragment.fragment();
        if (!textFragment.isValid() ||
            !textFragment.charFormat().isImageFormat())
          continue;
        hasRenderedCapture = textFragment.charFormat().toImageFormat().name() ==
                             captureInfo.absoluteFilePath();
        if (hasRenderedCapture)
          break;
      }
      if (hasRenderedCapture)
        break;
    }
  }
  EXPECT_TRUE(hasRenderedCapture) << "pasting capture renders image inline";

  const QString markdownLink =
      QStringLiteral("![image](%1)").arg(captureInfo.absoluteFilePath());
  EXPECT_TRUE(editor && editor->toMarkdown().contains(markdownLink))
      << "rendered capture serializes as markdown image link";

  const QString markdownPath = markdownDirectory.filePath("notes.md");
  EXPECT_TRUE(DMFX::saveScratchPadMarkdown(&window, markdownPath))
      << "save Scratchpad markdown";

  QFile markdownFile(markdownPath);
  EXPECT_TRUE(markdownFile.open(QIODevice::ReadOnly | QIODevice::Text))
      << "open saved markdown file";
  const QString markdownContents = QString::fromUtf8(markdownFile.readAll());
  EXPECT_TRUE(markdownContents.contains(QStringLiteral("Capture notes")))
      << "saved markdown preserves Scratchpad text";
  EXPECT_TRUE(markdownContents.contains(markdownLink))
      << "saved markdown preserves capture link";

  QTextDocument reopenedMarkdown;
  reopenedMarkdown.setMarkdown(markdownContents);
  const QImage reopenedImage = qvariant_cast<QImage>(reopenedMarkdown.resource(
      QTextDocument::ImageResource, QUrl(captureInfo.absoluteFilePath())));
  EXPECT_FALSE(reopenedImage.isNull())
      << "reopened markdown resolves the saved capture image";

  if (testing::Test::HasFailure())
    return;
  std::cout << "Capture persistence and Scratchpad markdown probe passed\n";
}
