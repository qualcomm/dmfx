//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QMouseEvent>
#include <QPainter>
#include <dm/Widgets/ClosableHeaderView.h>

using namespace DMFX;

ClosableHeaderView::ClosableHeaderView(Qt::Orientation orientation,
                                       QWidget *parent)
    : QHeaderView(orientation, parent) {
  setMouseTracking(true);
  viewport()->setMouseTracking(true);
}

QRect ClosableHeaderView::closeBtnRect(const QRect &sectionRect) const {
  return QRect(sectionRect.right() - BtnSize - BtnMargin,
               sectionRect.top() + (sectionRect.height() - BtnSize) / 2,
               BtnSize, BtnSize);
}

void ClosableHeaderView::paintSection(QPainter *painter, const QRect &rect,
                                      int logicalIndex) const {
  painter->save();
  QHeaderView::paintSection(painter, rect, logicalIndex);
  painter->restore();

  if (logicalIndex != HoveredSection)
    return;

  const QRect buttonRect = closeBtnRect(rect);
  painter->save();
  painter->setRenderHint(QPainter::Antialiasing);
  painter->setPen(Qt::NoPen);
  painter->setBrush(QColor(200, 80, 80, 200));
  painter->drawEllipse(buttonRect);

  painter->setPen(QPen(Qt::white, 1.8));
  constexpr int margin = 3;
  painter->drawLine(buttonRect.left() + margin, buttonRect.top() + margin,
                    buttonRect.right() - margin, buttonRect.bottom() - margin);
  painter->drawLine(buttonRect.right() - margin, buttonRect.top() + margin,
                    buttonRect.left() + margin, buttonRect.bottom() - margin);
  painter->restore();
}

bool ClosableHeaderView::viewportEvent(QEvent *event) {
  if (event->type() == QEvent::MouseMove) {
    auto *mouseEvent = static_cast<QMouseEvent *>(event);
    const int logicalIndex = logicalIndexAt(mouseEvent->pos());
    bool onCloseButton = false;
    if (logicalIndex >= 0) {
      const QRect sectionRect(sectionViewportPosition(logicalIndex), 0,
                              sectionSize(logicalIndex), viewport()->height());
      onCloseButton = closeBtnRect(sectionRect).contains(mouseEvent->pos());
    }
    if (logicalIndex != HoveredSection || onCloseButton != HoverOnCloseBtn) {
      HoveredSection = logicalIndex;
      HoverOnCloseBtn = onCloseButton;
      viewport()->update();
    }
  } else if (event->type() == QEvent::Leave) {
    if (HoveredSection != -1 || HoverOnCloseBtn) {
      HoveredSection = -1;
      HoverOnCloseBtn = false;
      viewport()->update();
    }
  } else if (event->type() == QEvent::MouseButtonPress) {
    auto *mouseEvent = static_cast<QMouseEvent *>(event);
    if (mouseEvent->button() == Qt::LeftButton && HoverOnCloseBtn &&
        HoveredSection >= 0) {
      emit sectionCloseClicked(HoveredSection);
      return true;
    }
  }
  return QHeaderView::viewportEvent(event);
}

void ClosableHeaderView::mouseMoveEvent(QMouseEvent *event) {
  const int logicalIndex = logicalIndexAt(event->pos());
  if (logicalIndex != HoveredSection) {
    HoveredSection = logicalIndex;
    viewport()->update();
  }
  QHeaderView::mouseMoveEvent(event);
}

void ClosableHeaderView::mousePressEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton) {
    const int logicalIndex = logicalIndexAt(event->pos());
    if (logicalIndex >= 0) {
      const QRect sectionRect(sectionViewportPosition(logicalIndex), 0,
                              sectionSize(logicalIndex), height());
      if (closeBtnRect(sectionRect).contains(event->pos())) {
        emit sectionCloseClicked(logicalIndex);
        return;
      }
    }
  }
  QHeaderView::mousePressEvent(event);
}

void ClosableHeaderView::leaveEvent(QEvent *event) {
  if (HoveredSection != -1) {
    HoveredSection = -1;
    viewport()->update();
  }
  QHeaderView::leaveEvent(event);
}

#include <dm/Widgets/moc_ClosableHeaderView.cpp>
