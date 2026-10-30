//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Layout/ViewLoadingOverlay.h>

#include <QApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPaintEvent>
#include <QPainter>
#include <QStringList>
#include <QTimer>
#include <QVBoxLayout>
#include <dm/Config/MapConfig.h>

using namespace DMFX;

namespace {

constexpr const char *OverlayObjectName = "DMFXLoadingOverlay";
constexpr const char *OverlayShowCountProperty = "dmLoadingOverlayShownCount";
constexpr const char *OverlayHideCountProperty = "dmLoadingOverlayHiddenCount";
constexpr const char *OverlayVisibleProperty = "dmLoadingOverlayVisible";

QString stateNameFromState(const DMFXState *state) {
  if (!state)
    return QStringLiteral("Unknown State");
  if (state->isIdle())
    return QStringLiteral("Idle");
  if (state->isWait())
    return QStringLiteral("Waiting");
  if (state->isBusy())
    return QStringLiteral("Busy");
  if (state->isFatal())
    return QStringLiteral("Fatal Error");
  return QStringLiteral("Unknown State");
}

QString stripStateSuffix(const QString &title) {
  static const QStringList stateSuffixes = {
      QStringLiteral(" [Idle]"), QStringLiteral(" [Waiting]"),
      QStringLiteral(" [Busy]"), QStringLiteral(" [Fatal Error]"),
      QStringLiteral(" [Unknown State]")};
  for (const QString &suffix : stateSuffixes) {
    if (title.endsWith(suffix))
      return title.left(title.size() - suffix.size());
  }
  return title;
}

void updateWindowTitleForState(QWidget *host, const QString &stateName) {
  if (!host)
    return;

  const QString baseTitle = stripStateSuffix(host->windowTitle());
  if (baseTitle.trimmed().isEmpty())
    return;

  if (stateName == QStringLiteral("Idle")) {
    host->setWindowTitle(baseTitle);
    return;
  }

  host->setWindowTitle(baseTitle + QStringLiteral(" [") + stateName +
                       QStringLiteral("]"));
}

} // namespace

LoadingSpinnerWidget::LoadingSpinnerWidget(QWidget *parent) : QWidget(parent) {
  setObjectName("DMFXLoadingSpinner");
  setAttribute(Qt::WA_TranslucentBackground, true);
  Timer = new QTimer(this);
  Timer->setInterval(16);
  connect(Timer, &QTimer::timeout, this, [this]() {
    Angle += 8.0;
    if (Angle >= 360.0)
      Angle -= 360.0;
    update();
  });
  Timer->start();
}

QSize LoadingSpinnerWidget::sizeHint() const { return QSize(44, 44); }

void LoadingSpinnerWidget::paintEvent(QPaintEvent *event) {
  QWidget::paintEvent(event);

  const int penWidth = 4;
  const QRectF arcRect(penWidth, penWidth, width() - (2.0 * penWidth),
                       height() - (2.0 * penWidth));

  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing, true);

  QPen trackPen(QColor(255, 255, 255, 64), penWidth, Qt::SolidLine,
                Qt::RoundCap);
  painter.setPen(trackPen);
  painter.drawEllipse(arcRect);

  QConicalGradient gradient(arcRect.center(), -Angle);
  gradient.setColorAt(0.0, QColor(110, 231, 249));
  gradient.setColorAt(0.35, QColor(59, 130, 246));
  gradient.setColorAt(0.75, QColor(45, 212, 191));
  gradient.setColorAt(1.0, QColor(110, 231, 249));

  QPen arcPen(QBrush(gradient), penWidth, Qt::SolidLine, Qt::RoundCap);
  painter.setPen(arcPen);
  painter.drawArc(arcRect, static_cast<int>((90.0 - Angle) * 16), 128 * 16);
}

ViewLoadingOverlay::ViewLoadingOverlay(QWidget *host, const MapConfig *config)
    : QWidget(host), Host(host), Config(config) {
  setObjectName(OverlayObjectName);
  setAttribute(Qt::WA_StyledBackground, true);
  setAttribute(Qt::WA_DeleteOnClose, false);

  setStyleSheet("#DMFXLoadingOverlay {"
                " background-color: rgba(3, 10, 24, 110);"
                "}"
                "#DMFXLoadingCard {"
                " background-color: rgba(15, 23, 42, 220);"
                " border: 1px solid rgba(148, 163, 184, 120);"
                " border-radius: 14px;"
                "}"
                "#DMFXLoadingLabel {"
                " color: rgb(241, 245, 249);"
                " font-size: 13px;"
                " font-weight: 600;"
                "}"
                "#DMFXLoadingSubLabel {"
                " color: rgba(191, 219, 254, 220);"
                " font-size: 11px;"
                "}");

  auto *root = new QVBoxLayout(this);
  root->setContentsMargins(0, 0, 0, 0);
  root->setAlignment(Qt::AlignCenter);

  Card = new QWidget(this);
  Card->setObjectName("DMFXLoadingCard");

  auto *cardLayout = new QVBoxLayout(Card);
  cardLayout->setContentsMargins(20, 16, 20, 16);
  cardLayout->setSpacing(8);

  auto *rowLayout = new QHBoxLayout();
  rowLayout->setContentsMargins(0, 0, 0, 0);
  rowLayout->setSpacing(12);

  Spinner = new LoadingSpinnerWidget(Card);
  rowLayout->addWidget(Spinner, 0, Qt::AlignVCenter);

  auto *textLayout = new QVBoxLayout();
  textLayout->setContentsMargins(0, 0, 0, 0);
  textLayout->setSpacing(3);

  Label = new QLabel(QStringLiteral("Loading view..."), Card);
  Label->setObjectName("DMFXLoadingLabel");
  Label->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
  textLayout->addWidget(Label);

  auto *subLabel = new QLabel(QStringLiteral("Please wait"), Card);
  subLabel->setObjectName("DMFXLoadingSubLabel");
  subLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
  textLayout->addWidget(subLabel);

  rowLayout->addLayout(textLayout, 1);
  cardLayout->addLayout(rowLayout);
  root->addWidget(Card, 0, Qt::AlignCenter);

  if (Host)
    Host->installEventFilter(this);

  hide();
}

bool ViewLoadingOverlay::eventFilter(QObject *watched, QEvent *event) {
  if (watched == Host.data()) {
    switch (event->type()) {
    case QEvent::Resize:
    case QEvent::Move:
    case QEvent::Show:
    case QEvent::LayoutRequest:
      syncGeometry();
      break;
    default:
      break;
    }
  }
  return QWidget::eventFilter(watched, event);
}

void ViewLoadingOverlay::syncGeometry() {
  if (!Host)
    return;
  setGeometry(Host->rect());
  raise();
}

void ViewLoadingOverlay::setMessage(const QString &message) {
  if (!Label)
    return;
  if (message.trimmed().isEmpty())
    Label->setText(QStringLiteral("Loading view..."));
  else
    Label->setText(message);
}

void ViewLoadingOverlay::bumpHostProperty(const char *name) {
  if (!Host)
    return;
  int value = Host->property(name).toInt();
  ++value;
  Host->setProperty(name, value);
}

void ViewLoadingOverlay::begin(const QString &message) {
  setMessage(message);
  ++ActiveCount;
  if (ActiveCount != 1)
    return;

  if (Config && Config->getDMFXState()) {
    Config->getDMFXState()->setStateOwnerName(message.toStdString());
    Config->getDMFXState()->setWait();
    updateWindowTitleForState(Host, stateNameFromState(Config->getDMFXState()));
  } else {
    updateWindowTitleForState(Host, QStringLiteral("Waiting"));
  }

  syncGeometry();
  show();
  raise();
  bumpHostProperty(OverlayShowCountProperty);
  if (Host)
    Host->setProperty(OverlayVisibleProperty, true);
  qApp->processEvents(QEventLoop::ExcludeUserInputEvents);
}

void ViewLoadingOverlay::end() {
  if (ActiveCount == 0)
    return;
  --ActiveCount;
  if (ActiveCount != 0)
    return;

  hide();
  bumpHostProperty(OverlayHideCountProperty);
  if (Host)
    Host->setProperty(OverlayVisibleProperty, false);

  if (Config && Config->getDMFXState()) {
    Config->getDMFXState()->setIdle();
    updateWindowTitleForState(Host, stateNameFromState(Config->getDMFXState()));
  } else {
    updateWindowTitleForState(Host, QStringLiteral("Idle"));
  }

  qApp->processEvents(QEventLoop::ExcludeUserInputEvents);
}

ScopedViewLoading::ScopedViewLoading(QWidget *host, const MapConfig *config,
                                     const QString &message)
    : Overlay(ensureViewLoadingOverlay(host, config)) {
  if (Overlay)
    Overlay->begin(message);
}

ScopedViewLoading::~ScopedViewLoading() {
  if (Overlay)
    Overlay->end();
}

ViewLoadingOverlay *DMFX::ensureViewLoadingOverlay(QWidget *host,
                                                   const MapConfig *config) {
  if (!host)
    return nullptr;

  if (auto *overlay =
          host->findChild<ViewLoadingOverlay *>(OverlayObjectName)) {
    if (config)
      overlay->setMapConfig(config);
    return overlay;
  }

  auto *overlay = new ViewLoadingOverlay(host, config);
  overlay->setObjectName(OverlayObjectName);
  host->setProperty(OverlayVisibleProperty, false);
  if (config && config->getDMFXState())
    updateWindowTitleForState(host, stateNameFromState(config->getDMFXState()));
  return overlay;
}

#include <dm/Layout/moc_ViewLoadingOverlay.cpp>
