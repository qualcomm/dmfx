//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QAbstractItemView>
#include <QApplication>
#include <QClipboard>
#include <QFile>
#include <QLabel>
#include <QMainWindow>
#include <QMouseEvent>
#include <QStyle>
#include <QTimer>
#include <dm/Charts/DMFXStatusBar.h>
#include <dm/Config/DMFXState.h>
#include <dm/Config/MapConfig.h>
#include <dm/Support/DMFXCapture.h>

using namespace DMFX;

namespace {
constexpr char ViewContentCopyHandlerObjectName[] = "DMFXViewContentCopy";

class ViewContentCopyHandler final : public QObject {
public:
  explicit ViewContentCopyHandler(QObject *parent) : QObject(parent) {
    setObjectName(ViewContentCopyHandlerObjectName);
  }

protected:
  bool eventFilter(QObject *watched, QEvent *event) override {
    if (!event || event->type() != QEvent::MouseButtonRelease)
      return QObject::eventFilter(watched, event);

    auto *mouseEvent = static_cast<QMouseEvent *>(event);
    if (mouseEvent->button() != Qt::RightButton)
      return QObject::eventFilter(watched, event);

    auto *viewport = qobject_cast<QWidget *>(watched);
    auto *itemView =
        viewport ? qobject_cast<QAbstractItemView *>(viewport->parentWidget())
                 : nullptr;
    if (!itemView || itemView->viewport() != viewport)
      return QObject::eventFilter(watched, event);

    const QModelIndex index =
        itemView->indexAt(mouseEvent->position().toPoint());
    if (!index.isValid())
      return QObject::eventFilter(watched, event);

    if (QClipboard *clipboard = QApplication::clipboard())
      clipboard->setText(index.data(Qt::DisplayRole).toString());

    auto *window = qobject_cast<QMainWindow *>(itemView->window());
    if (auto *statusBar =
            window ? qobject_cast<DMFXStatusBar *>(window->statusBar())
                   : nullptr) {
      statusBar->showTemporaryMessage(tr("Copied!"));
    } else if (window) {
      window->statusBar()->showMessage(tr("Copied!"), 2000);
    }

    return QObject::eventFilter(watched, event);
  }
};

void enableViewContentCopy() {
  if (!qApp || qApp->findChild<QObject *>(ViewContentCopyHandlerObjectName)) {
    return;
  }

  auto *handler = new ViewContentCopyHandler(qApp);
  qApp->installEventFilter(handler);
}

void setCaptureStatusMessage(void *context, const QString &message) {
  if (auto *statusBar = static_cast<DMFXStatusBar *>(context))
    statusBar->setStatusMessage(message, DMFX::StatusMessageSeverity::Info);
}

QString captureInputFilePath(const MapConfig *config) {
  if (!config)
    return QString();
  if (config->hasMapFile())
    return QString::fromStdString(config->getMapFileName());
  if (config->hasELFFile())
    return QString::fromStdString(config->getELFFileName());
  if (config->hasArchiveFile())
    return QString::fromStdString(config->getArchiveFileName());
  if (!config->getJSONFileName().empty())
    return QString::fromStdString(config->getJSONFileName());
  return QString();
}

void configureCapture(DMFXCapture *capture, const MapConfig *config,
                      DMFXStatusBar *statusBar) {
  if (!capture)
    return;
  capture->setInputFilePath(captureInputFilePath(config));
  capture->setStatusMessageHandler(setCaptureStatusMessage, statusBar);
  capture->ensureToolbar();
}
} // namespace

DMFXStatusBar::DMFXStatusBar(const MapConfig *config, QWidget *parent)
    : QStatusBar(parent) {
  if (config && config->getDMFXState()) {
    CurrentState = config->getDMFXState();
  } else {
    OwnedState = std::make_unique<DMFXState>();
    CurrentState = OwnedState.get();
  }

  StatusMessageLabel = new QLabel(this);
  StatusMessageLabel->setObjectName("DMFXStatusMessageLabel");
  StatusMessageLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
  addPermanentWidget(StatusMessageLabel, 0);

  // Keep the status bar present even while the application is idle. This is
  // important for plugin views, which may only report information here.
  setVisible(true);
  connect(CurrentState, &DMFXState::State_Idle, this,
          &DMFXStatusBar::setStateLabel, Qt::UniqueConnection);
  connect(CurrentState, &DMFXState::State_Wait, this,
          &DMFXStatusBar::setStateLabel, Qt::UniqueConnection);
  connect(CurrentState, &DMFXState::State_Busy, this,
          &DMFXStatusBar::setStateLabel, Qt::UniqueConnection);
  connect(CurrentState, &DMFXState::State_FatalError, this,
          &DMFXStatusBar::setStateLabel, Qt::UniqueConnection);
  configure();
  setStateLabel();
}

DMFXStatusBar *DMFXStatusBar::enable(QMainWindow *window,
                                     const MapConfig *config) {
  if (!window)
    return nullptr;
  enableViewContentCopy();
  if (auto *existing = qobject_cast<DMFXStatusBar *>(window->statusBar())) {
    configureCapture(DMFXCapture::forWindow(window), config, existing);
    return existing;
  }

  auto *statusBar = new DMFXStatusBar(config, window);
  window->setStatusBar(statusBar);
  configureCapture(DMFXCapture::forWindow(window), config, statusBar);
  return statusBar;
}

void DMFXStatusBar::configure() {
  std::unique_ptr<QFile> styleFile =
      std::make_unique<QFile>(":/StyleSheets/tableview_dark.qss", this);
  if (styleFile->open(QFile::ReadOnly))
    setStyleSheet(QString::fromLatin1(styleFile->readAll().trimmed()));

  StatusMessageLabel->setStyleSheet(
      "#DMFXStatusMessageLabel { padding-left: 12px; }"
      "#DMFXStatusMessageLabel[severity=info] { color: #eff0f1; }"
      "#DMFXStatusMessageLabel[severity=warning] { color: #facc15; }"
      "#DMFXStatusMessageLabel[severity=error] { color: #f87171; }"
      "#DMFXStatusMessageLabel[severity=alert] { color: #fb923c; "
      "font-weight: 700; }");
}

QString DMFXStatusBar::getLabelFromState() const {
  if (!CurrentState)
    return tr("Unknown State");
  if (CurrentState->isIdle())
    return tr("Idle");
  if (CurrentState->isWait())
    return tr("Waiting");
  if (CurrentState->isBusy())
    return tr("Busy");
  if (CurrentState->isFatal())
    return tr("Fatal Error");
  return tr("Unknown State");
}

void DMFXStatusBar::setStatusMessage(const QString &message,
                                     DMFX::StatusMessageSeverity severity) {
  StatusMessage = message.trimmed();
  StatusMessageSeverity = severity;
  updateStatusMessageLabel();
}

void DMFXStatusBar::showTemporaryMessage(const QString &message, int timeoutMs,
                                         DMFX::StatusMessageSeverity severity) {
  if (!HasTemporaryMessage) {
    PreviousTemporaryMessage = StatusMessage;
    PreviousTemporaryMessageSeverity = StatusMessageSeverity;
    HasTemporaryMessage = true;
  }

  const uint64_t sequence = ++TemporaryMessageSequence;
  StatusMessage = message.trimmed();
  StatusMessageSeverity = severity;
  updateStatusMessageLabel();
  QTimer::singleShot(timeoutMs, this, [this, sequence]() {
    if (sequence != TemporaryMessageSequence)
      return;

    StatusMessage = PreviousTemporaryMessage;
    StatusMessageSeverity = PreviousTemporaryMessageSeverity;
    HasTemporaryMessage = false;
    updateStatusMessageLabel();
  });
}

void DMFXStatusBar::clearStatusMessage() {
  StatusMessage.clear();
  StatusMessageSeverity = DMFX::StatusMessageSeverity::Info;
  updateStatusMessageLabel();
}

void DMFXStatusBar::updateStatusMessageLabel() {
  if (!StatusMessageLabel)
    return;

  QString severityName = "info";
  const QString displayMessage = StatusMessage;
  switch (StatusMessageSeverity) {
  case DMFX::StatusMessageSeverity::Warning:
    severityName = "warning";
    break;
  case DMFX::StatusMessageSeverity::Error:
    severityName = "error";
    break;
  case DMFX::StatusMessageSeverity::Alert:
    severityName = "alert";
    break;
  case DMFX::StatusMessageSeverity::Info:
    break;
  }

  StatusMessageLabel->setProperty("severity", severityName);
  StatusMessageLabel->setText(displayMessage);
  StatusMessageLabel->setVisible(!StatusMessage.isEmpty());
  StatusMessageLabel->style()->unpolish(StatusMessageLabel);
  StatusMessageLabel->style()->polish(StatusMessageLabel);
  StatusMessageLabel->update();
}

DMFXStatusBar::~DMFXStatusBar() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying DMFXStatusBar\n";
#endif
}

void DMFXStatusBar::setStateLabel() {
  setVisible(true);
  showMessage(getLabelFromState());
  // Process events on queue before doing heavy computation.
  if (qApp)
    qApp->processEvents();
}

#include <dm/Charts/moc_DMFXStatusBar.cpp>
