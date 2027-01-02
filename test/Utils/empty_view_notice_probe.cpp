// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QLabel>
#include <QMainWindow>
#include <QTimer>

#include <dm/Charts/DMFXStatusBar.h>
#include <dm/Layout/EmptyViewNotice.h>

#include <iostream>

namespace {
void waitFor(int milliseconds) {
  QEventLoop eventLoop;
  QTimer::singleShot(milliseconds, &eventLoop, &QEventLoop::quit);
  eventLoop.exec();
}

QList<QLabel *> notifications(const QMainWindow &window) {
  return window.findChildren<QLabel *>(
      QStringLiteral("DMFXEmptyViewNotification"));
}
} // namespace

TEST(EmptyViewNotice, ReplacesAndExpires) {
  QMainWindow window;
  auto *statusBar = DMFX::DMFXStatusBar::enable(&window);
  ASSERT_NE(nullptr, statusBar) << "find DMFX status bar";
  const QString previousMessage = QStringLiteral("Previous message");
  statusBar->setStatusMessage(previousMessage,
                              DMFX::StatusMessageSeverity::Info);
  window.resize(640, 480);
  window.show();
  QCoreApplication::processEvents();

  const QString rules = QStringLiteral("The Rules view has no data to show.");
  DMFX::showEmptyViewNotice(&window, QStringLiteral("Rules"));
  ASSERT_EQ(1, notifications(window).size()) << "show the first notice";
  EXPECT_EQ(rules, notifications(window).front()->text());
  EXPECT_EQ(rules, statusBar->statusMessage());

  // Replace the notice halfway through its five seconds.
  waitFor(2500);
  const QString segments =
      QStringLiteral("The Segments view has no data to show.");
  DMFX::showEmptyViewNotice(&window, QStringLiteral("Segments"));
  QElapsedTimer sinceReplacement;
  sinceReplacement.start();

  // The timeout of the first notice passes here and must not end the second.
  waitFor(3000);
  ASSERT_EQ(1, notifications(window).size()) << "keep only the second notice";
  EXPECT_TRUE(notifications(window).front()->isVisible());
  EXPECT_EQ(segments, notifications(window).front()->text());
  EXPECT_EQ(segments, statusBar->statusMessage());

  while (sinceReplacement.elapsed() < 10000 &&
         (!notifications(window).isEmpty() ||
          statusBar->statusMessage() != previousMessage))
    waitFor(50);
  EXPECT_TRUE(notifications(window).isEmpty()) << "remove the expired notice";
  EXPECT_EQ(previousMessage, statusBar->statusMessage())
      << "restore the previous status message";

  if (testing::Test::HasFailure())
    return;

  std::cout << "Empty view notice probe passed\n";
}
