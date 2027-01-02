//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Layout/EmptyViewNotice.h>

#include <QCoreApplication>
#include <QLabel>
#include <QMainWindow>
#include <QTimer>
#include <dm/Charts/DMFXStatusBar.h>

namespace {
constexpr const char *NotificationObjectName = "DMFXEmptyViewNotification";
constexpr int NoticeTimeoutMs = 5000;
} // namespace

void DMFX::showEmptyViewNotice(QMainWindow *host, const QString &viewName) {
  if (!host)
    return;

  const QString message =
      QCoreApplication::translate("DMFX::EmptyViewNotice",
                                  "The %1 view has no data to show.")
          .arg(viewName);
  if (auto *statusBar = qobject_cast<DMFXStatusBar *>(host->statusBar()))
    statusBar->showTemporaryMessage(message, NoticeTimeoutMs,
                                    StatusMessageSeverity::Warning);

  delete host->findChild<QLabel *>(NotificationObjectName);
  auto *notification = new QLabel(message, host);
  notification->setObjectName(NotificationObjectName);
  notification->setAttribute(Qt::WA_TransparentForMouseEvents);
  notification->setStyleSheet("#DMFXEmptyViewNotification {"
                              " background-color: rgb(15, 23, 42);"
                              " border: 1px solid #facc15;"
                              " border-radius: 14px;"
                              " color: rgb(241, 245, 249);"
                              " font-size: 13px;"
                              " font-weight: 600;"
                              " padding: 16px 20px;"
                              "}");
  notification->adjustSize();
  notification->move(host->rect().center() - notification->rect().center());
  notification->show();
  notification->raise();
  QTimer::singleShot(NoticeTimeoutMs, notification, &QObject::deleteLater);
}
