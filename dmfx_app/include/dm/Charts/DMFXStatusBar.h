//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CONFIG_DMFXSTATUSBAR_H
#define DM_CONFIG_DMFXSTATUSBAR_H

#include <QLabel>
#include <QMainWindow>
#include <QStatusBar>
#include <memory>

#include <dm/Plugin/StatusMessage.h>

namespace DMFX {

class DMFXState;
class MapConfig;

class DMFXStatusBar : public QStatusBar {
  Q_OBJECT

public:
  explicit DMFXStatusBar(const MapConfig *config = nullptr,
                         QWidget *parent = nullptr);
  ~DMFXStatusBar() override;

  static DMFXStatusBar *enable(QMainWindow *window,
                               const MapConfig *config = nullptr);

  void configure();
  QString getLabelFromState() const;
  void setStatusMessage(
      const QString &message,
      DMFX::StatusMessageSeverity severity = DMFX::StatusMessageSeverity::Info);
  void showTemporaryMessage(
      const QString &message, int timeoutMs = 2000,
      DMFX::StatusMessageSeverity severity = DMFX::StatusMessageSeverity::Info);
  void clearStatusMessage();
  QString statusMessage() const { return StatusMessage; }
  DMFX::StatusMessageSeverity statusMessageSeverity() const {
    return StatusMessageSeverity;
  }

public Q_SLOTS:
  void setStateLabel();

private:
  void updateStatusMessageLabel();

  const DMFXState *CurrentState = nullptr;
  std::unique_ptr<DMFXState> OwnedState;
  QLabel *StatusMessageLabel = nullptr;
  QString StatusMessage;
  DMFX::StatusMessageSeverity StatusMessageSeverity =
      DMFX::StatusMessageSeverity::Info;
  uint64_t TemporaryMessageSequence = 0;
  QString PreviousTemporaryMessage;
  DMFX::StatusMessageSeverity PreviousTemporaryMessageSeverity =
      DMFX::StatusMessageSeverity::Info;
  bool HasTemporaryMessage = false;
};

} // Namespace DMFX

#endif // DM_CONFIG_DMFXSTATUSBAR_H
