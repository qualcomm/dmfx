//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CONFIG_DMFXSTATE_H
#define DM_CONFIG_DMFXSTATE_H

#include <QObject>
#include <cstdint>

namespace DMFX {

class MapConfig;
class DMFXInfo;
class DMFXState : public QObject {
  Q_OBJECT

  // Various states of DMFX.
  enum State : uint8_t {
    Idle,       /* Idle */
    Wait,       /* Loading Data */
    Busy,       /* Busy */
    FatalError, /* Fatal Error */
  };

public:
  DMFXState();
  virtual ~DMFXState();
  State getState() const;
  virtual bool isIdle() const { return CurrentState == State::Idle; }
  virtual bool isBusy() const { return CurrentState == State::Busy; }
  virtual bool isWait() const { return CurrentState == State::Wait; }
  virtual bool isFatal() const { return CurrentState == State::FatalError; }
  const std::string getStateOwnerName() const { return StateOwner; }
  void setStateOwnerName(const std::string stateOwner) {
    StateOwner = stateOwner;
  }

protected:
  // Default state is set to Idle.
  State CurrentState = State::Idle;
  // State Change Caller Name.
  std::string StateOwner;

Q_SIGNALS:
  void State_Idle();
  void State_Wait();
  void State_Busy();
  void State_FatalError();

public Q_SLOTS:
  virtual void setIdle();
  virtual void setBusy();
  virtual void setWait();
  virtual void setFatal();
};

// DMFXBusyToIdle can be used to change state to busy and back to idle.
struct DMFXBusyToIdle {
  explicit DMFXBusyToIdle(std::string stateOwner, const MapConfig *config);
  ~DMFXBusyToIdle();

private:
  const MapConfig *Config;
};

// DMFXWaitToIdle can be used to change state to Wait and back to idle.
struct DMFXWaitToIdle {
  explicit DMFXWaitToIdle(std::string stateOwner, const MapConfig *config);
  ~DMFXWaitToIdle();

private:
  const MapConfig *Config;
};

// DMFXFatalToIdle can be used to change state to Fatal and back to idle.
struct DMFXFatalToIdle {
  explicit DMFXFatalToIdle(std::string stateOwner, const MapConfig *config);
  ~DMFXFatalToIdle();

private:
  const MapConfig *Config;
};

} // Namespace DMFX

#endif // DM_CONFIG_DMFXSTATE_H
