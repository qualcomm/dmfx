//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QKeyEvent>
#include <QMainWindow>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QRegularExpression>
#include <QToolBar>
#include <QWidget>
#include <dm/Support/DMFXCapture.h>

namespace DMFX {
namespace {

constexpr const char *CaptureObjectName = "DMFXCapture";
constexpr const char *CaptureActionObjectName = "CaptureAction";
constexpr const char *CaptureToolbarObjectName = "DMFXCaptureToolBar";
constexpr const char *CaptureOverlayObjectName = "DMFXCaptureOverlay";
constexpr const char *CaptureFilePathMimeType =
    "application/x-dmfx-capture-file-path";

QString sanitizeFileNamePart(QString value, const QString &fallback) {
  value = value.trimmed();
  value.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9._-]+")),
                QStringLiteral("_"));
  while (value.startsWith(QLatin1Char('_')))
    value.remove(0, 1);
  while (value.endsWith(QLatin1Char('_')))
    value.chop(1);
  return value.isEmpty() ? fallback : value;
}

class CaptureOverlay final : public QWidget {
public:
  CaptureOverlay(DMFXCapture *capture, QMainWindow *window,
                 const QPixmap &background)
      : QWidget(window), Capture(capture), Window(window),
        Background(background) {
    setObjectName(CaptureOverlayObjectName);
    setAttribute(Qt::WA_OpaquePaintEvent, false);
    setMouseTracking(true);
    setCursor(Qt::CrossCursor);
    setFocusPolicy(Qt::StrongFocus);
  }

protected:
  void paintEvent(QPaintEvent *) override {
    QPainter painter(this);
    if (!Background.isNull())
      painter.drawPixmap(rect(), Background);
    else
      painter.fillRect(rect(), palette().window());
    painter.fillRect(rect(), QColor(0, 0, 0, 80));
    if (!Selecting && Selection.isNull())
      return;

    const QRect selection = Selection.normalized();
    if (!Background.isNull()) {
      painter.save();
      painter.setClipRect(selection);
      painter.drawPixmap(rect(), Background);
      painter.restore();
    }
    painter.setPen(QPen(QColor(30, 144, 255), 2, Qt::DashLine));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(selection.adjusted(1, 1, -1, -1));
  }

  void mousePressEvent(QMouseEvent *event) override {
    if (event->button() != Qt::LeftButton) {
      event->ignore();
      return;
    }
    Selecting = true;
    Origin = event->position().toPoint();
    Selection = QRect(Origin, QSize());
    update();
    event->accept();
  }

  void mouseMoveEvent(QMouseEvent *event) override {
    if (!Selecting)
      return;
    Selection = QRect(Origin, event->position().toPoint()).normalized();
    update();
  }

  void mouseReleaseEvent(QMouseEvent *event) override {
    if (!Selecting || event->button() != Qt::LeftButton)
      return;

    Selecting = false;
    Selection = QRect(Origin, event->position().toPoint())
                    .normalized()
                    .intersected(rect());
    if (Selection.width() < 2 || Selection.height() < 2) {
      cancel();
      return;
    }

    // Hide the overlay before grabbing so selection chrome is not included.
    hide();
    const QImage image = Window->grab(Selection).toImage();
    if (Capture)
      Capture->completeCapture(image);
    deleteLater();
    event->accept();
  }

  void keyPressEvent(QKeyEvent *event) override {
    if (event->key() == Qt::Key_Escape) {
      cancel();
      event->accept();
      return;
    }
    QWidget::keyPressEvent(event);
  }

private:
  void cancel() {
    Selecting = false;
    hide();
    deleteLater();
  }

  DMFXCapture *Capture = nullptr;
  QMainWindow *Window = nullptr;
  QPoint Origin;
  QRect Selection;
  QPixmap Background;
  bool Selecting = false;
};

} // namespace

DMFXCapture::DMFXCapture(QMainWindow *window)
    : QObject(window), Window(window) {
  setObjectName(CaptureObjectName);
}

DMFXCapture *DMFXCapture::forWindow(QMainWindow *window) {
  if (!window)
    return nullptr;

  for (QObject *child : window->children()) {
    if (auto *capture = dynamic_cast<DMFXCapture *>(child))
      return capture;
  }
  return new DMFXCapture(window);
}

QAction *DMFXCapture::findCaptureAction(QMainWindow *window) {
  if (!window)
    return nullptr;
  for (QAction *action : window->findChildren<QAction *>()) {
    if (action && action->objectName() == CaptureActionObjectName)
      return action;
  }
  return nullptr;
}

QAction *DMFXCapture::addToolbarAction(QToolBar *toolbar) {
  if (!toolbar || !Window)
    return nullptr;

  QAction *captureAction = findCaptureAction(Window);
  if (!captureAction) {
    captureAction = new QAction(tr("Capture"), Window);
    captureAction->setObjectName(CaptureActionObjectName);
    QObject::connect(captureAction, &QAction::triggered, this,
                     &DMFXCapture::startCapture, Qt::UniqueConnection);
  }

  // Keep one Capture button per window. This also moves the fallback action
  // into a view-specific toolbar when one is later created.
  for (QToolBar *candidate : Window->findChildren<QToolBar *>()) {
    if (candidate != toolbar)
      candidate->removeAction(captureAction);
  }
  if (!toolbar->actions().contains(captureAction))
    toolbar->addAction(captureAction);

  for (QToolBar *candidate : Window->findChildren<QToolBar *>()) {
    if (candidate == toolbar ||
        candidate->objectName() != CaptureToolbarObjectName)
      continue;
    candidate->hide();
    candidate->deleteLater();
  }
  return captureAction;
}

QToolBar *DMFXCapture::ensureToolbar() {
  if (!Window)
    return nullptr;
  if (QToolBar *toolbar =
          Window->findChild<QToolBar *>(QStringLiteral("DMFXCaptureToolBar")))
    return toolbar;

  auto *toolbar = new QToolBar(tr("DMFX"), Window);
  toolbar->setObjectName(CaptureToolbarObjectName);
  toolbar->setMovable(false);
  Window->addToolBar(Qt::TopToolBarArea, toolbar);
  addToolbarAction(toolbar);
  return toolbar;
}

void DMFXCapture::setInputFilePath(const QString &filePath) {
  InputFilePath = filePath;
}

void DMFXCapture::setStatusMessageHandler(StatusMessageHandler handler,
                                          void *context) {
  MessageHandler = handler;
  StatusMessageContext = context;
}

void DMFXCapture::startCapture() {
  if (!Window)
    return;
  if (auto *existing =
          Window->findChild<QWidget *>(QStringLiteral("DMFXCaptureOverlay"))) {
    existing->raise();
    existing->setFocus();
    return;
  }

  const QPixmap background = Window->grab();
  auto *overlay = new CaptureOverlay(this, Window, background);
  overlay->setGeometry(Window->rect());
  overlay->raise();
  overlay->show();
  overlay->setFocus();
}

const char *DMFXCapture::captureFilePathMimeType() {
  return CaptureFilePathMimeType;
}

QString DMFXCapture::captureViewName() const {
  QString viewName = Window ? Window->windowTitle() : QString();
  const QString separator = QStringLiteral("  -  ");
  const qsizetype separatorIndex = viewName.lastIndexOf(separator);
  if (separatorIndex >= 0)
    viewName = viewName.mid(separatorIndex + separator.size());
  if (viewName.isEmpty() && Window)
    viewName = QString::fromLatin1(Window->metaObject()->className());
  if (viewName.endsWith(QStringLiteral("Window")))
    viewName.chop(6);
  return sanitizeFileNamePart(viewName, QStringLiteral("View"));
}

QString DMFXCapture::captureFilePath() const {
  const QFileInfo inputInfo(InputFilePath);
  const QString directory =
      InputFilePath.isEmpty() ? QDir::currentPath() : inputInfo.absolutePath();
  const QString inputName =
      sanitizeFileNamePart(inputInfo.fileName(), QStringLiteral("input"));
  const QString timestamp = QDateTime::currentDateTime().toString(
      QStringLiteral("yyyyMMdd_HHmmss_zzz"));
  const QString fileName = QStringLiteral("capture_%1_%2_%3_DMFXV1.png")
                               .arg(timestamp, inputName, captureViewName());
  return QDir(directory).filePath(fileName);
}

QString DMFXCapture::completeCapture(const QImage &image) {
  if (image.isNull())
    return QString();

  QString filePath = captureFilePath();
  bool saved = image.save(filePath, "PNG");
  if (!saved && QFileInfo(filePath).absolutePath() != QDir::currentPath()) {
    filePath = QDir::current().filePath(QFileInfo(filePath).fileName());
    saved = image.save(filePath, "PNG");
  }

  if (QClipboard *clipboard = QApplication::clipboard()) {
    auto *mimeData = new QMimeData();
    mimeData->setImageData(image);
    if (saved)
      mimeData->setData(CaptureFilePathMimeType, filePath.toUtf8());
    clipboard->setMimeData(mimeData);
  }

  notifyCaptureCompleted(filePath, saved);
  return saved ? filePath : QString();
}

void DMFXCapture::notifyCaptureCompleted(const QString &filePath, bool saved) {
  if (!MessageHandler)
    return;
  const QString message =
      saved ? tr("Screenshot copied to clipboard and saved as %1")
                  .arg(QDir::toNativeSeparators(filePath))
            : tr("Screenshot copied to clipboard; unable to save PNG");
  MessageHandler(StatusMessageContext, message);
}

} // namespace DMFX
