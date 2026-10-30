//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QWidget>
#include <QtWidgets/QApplication>
#include <dm/Config/DMFXState.h>
#include <dm/Config/MapConfig.h>

using namespace DMFX;

DMFXState::DMFXState() : QObject() {}

DMFXState::~DMFXState() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying DMFXState\n";
#endif
}

DMFXState::State DMFXState::getState() const { return CurrentState; }

void DMFXState::setIdle() {
  QWidget *obj = dynamic_cast<QWidget *>(sender());
  CurrentState = State::Idle;
  emit State_Idle();
  if (!obj) {
    // Restore cursor from wait state
    QApplication::restoreOverrideCursor();
    return;
  }
  if (obj->parentWidget())
    obj = obj->parentWidget();
  // Restore cursor from wait state
  obj->unsetCursor();
}

void DMFXState::setBusy() {
  QWidget *obj = dynamic_cast<QWidget *>(sender());
  CurrentState = State::Busy;
  emit State_Busy();
  if (!obj) {
    // Change cursor to Wait Cursor
    QApplication::setOverrideCursor(Qt::WaitCursor);
    return;
  }
  if (obj->parentWidget())
    obj = obj->parentWidget();
  // Change cursor to Wait Cursor
  obj->setCursor(Qt::WaitCursor);
}

void DMFXState::setWait() {
  QWidget *obj = dynamic_cast<QWidget *>(sender());
  CurrentState = State::Wait;
  emit State_Wait();
  if (!obj) {
    // Change cursor to Wait Cursor
    QApplication::setOverrideCursor(Qt::WaitCursor);
    return;
  }
  if (obj->parentWidget())
    obj = obj->parentWidget();
  // Change cursor to Wait Cursor
  obj->setCursor(Qt::WaitCursor);
}

void DMFXState::setFatal() {
  QWidget *obj = dynamic_cast<QWidget *>(sender());
  CurrentState = State::FatalError;
  emit State_FatalError();
  if (!obj) {
    // Change cursor to Wait Cursor
    QApplication::setOverrideCursor(Qt::WaitCursor);
    return;
  }
  if (obj->parentWidget())
    obj = obj->parentWidget();
  // Change cursor to Wait Cursor
  obj->setCursor(Qt::WaitCursor);
}

DMFXBusyToIdle::DMFXBusyToIdle(std::string stateOwner, const MapConfig *config)
    : Config(config) {
  Config->getDMFXState()->setStateOwnerName(stateOwner);
  Config->getDMFXState()->setBusy();
}
DMFXBusyToIdle::~DMFXBusyToIdle() { Config->getDMFXState()->setIdle(); }

DMFXWaitToIdle::DMFXWaitToIdle(std::string stateOwner, const MapConfig *config)
    : Config(config) {
  Config->getDMFXState()->setStateOwnerName(stateOwner);
  Config->getDMFXState()->setWait();
}
DMFXWaitToIdle::~DMFXWaitToIdle() { Config->getDMFXState()->setIdle(); }

DMFXFatalToIdle::DMFXFatalToIdle(std::string stateOwner,
                                 const MapConfig *config)
    : Config(config) {
  Config->getDMFXState()->setStateOwnerName(stateOwner);
  Config->getDMFXState()->setFatal();
}
DMFXFatalToIdle::~DMFXFatalToIdle() { Config->getDMFXState()->setIdle(); }

#include <dm/Config/moc_DMFXState.cpp>
