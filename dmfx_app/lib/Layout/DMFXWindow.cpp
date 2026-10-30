//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QApplication>
#include <QMessageBox>
#include <QMouseEvent>
#include <dm/Charts/DMFXStatusBar.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/DMFXWindow.h>
#include <dm/Layout/LogProWindow.h>

using namespace DMFX;

DMFXWindow::DMFXWindow(QWidget *parent, const MapConfig *config,
                       DMFX::DMFXInfo *DInfo, const DMFX::MapData *mapData)
    : QMainWindow(parent), Config(config), DMFXInfo(DInfo), MapData(mapData) {
  DMFXStatusBar::enable(this, Config);
  // Connect state change signals
  connect(this, &DMFXWindow::setWaitState, Config->getDMFXState(),
          &DMFXState::setWait, Qt::DirectConnection);
  connect(this, &DMFXWindow::setIdleState, Config->getDMFXState(),
          &DMFXState::setIdle, Qt::DirectConnection);
}

void DMFXWindow::showPopUpMessages(const std::string msg) const {
  QMessageBox helpTextBox;
  helpTextBox.setText(QString::fromStdString(msg));
  helpTextBox.exec();
}

void DMFXWindow::showActivityLog() {
  // Get new window every time to get refreshed data.
  delete LogProWindow;
  LogProWindow = new DMFX::LogProWindow(Config, DMFXInfo, MapData, nullptr);
  LogProWindow->showWindow();
}

DMFXWindow::~DMFXWindow() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying DMFXWindow"
            << "\n";
#endif
  delete LogProWindow;
}

void DMFXWindow::quitDMFX() {
  QMessageBox::StandardButton resBtn = QMessageBox::question(
      this, tr("DMFX"), tr("Exit DMFX?\n"), QMessageBox::No | QMessageBox::Yes,
      QMessageBox::Yes);
  if (resBtn == QMessageBox::Yes) {
    connect(this, &DMFXWindow::quitDMFXSignal, this,
            &QApplication::closeAllWindows, Qt::QueuedConnection);
    emit quitDMFXSignal();
  }
}

#include <dm/Layout/moc_DMFXWindow.cpp>
