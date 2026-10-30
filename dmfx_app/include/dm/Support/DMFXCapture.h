//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_SUPPORT_DMFXCAPTURE_H
#define DM_SUPPORT_DMFXCAPTURE_H

#include <QObject>
#include <QString>

class QAction;
class QImage;
class QMainWindow;
class QToolBar;

namespace DMFX {

class DMFXCapture final : public QObject {
public:
  using StatusMessageHandler = void (*)(void *, const QString &);

  explicit DMFXCapture(QMainWindow *window);

  static DMFXCapture *forWindow(QMainWindow *window);

  QAction *addToolbarAction(QToolBar *toolbar);
  QToolBar *ensureToolbar();
  void setInputFilePath(const QString &filePath);
  void setStatusMessageHandler(StatusMessageHandler handler, void *context);
  QString completeCapture(const QImage &image);

  static const char *captureFilePathMimeType();

private:
  void startCapture();
  static QAction *findCaptureAction(QMainWindow *window);

  QString captureFilePath() const;
  QString captureViewName() const;
  void notifyCaptureCompleted(const QString &filePath, bool saved);

  QMainWindow *Window = nullptr;
  QString InputFilePath;
  StatusMessageHandler MessageHandler = nullptr;
  void *StatusMessageContext = nullptr;
};

} // namespace DMFX

#endif // DM_SUPPORT_DMFXCAPTURE_H
