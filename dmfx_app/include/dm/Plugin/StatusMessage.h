//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_PLUGIN_STATUSMESSAGE_H
#define DM_PLUGIN_STATUSMESSAGE_H

namespace DMFX {

// Severity used to present arbitrary view and plugin status messages.
enum class StatusMessageSeverity {
  Info,
  Warning,
  Error,
  Alert,
};

} // Namespace DMFX

#endif // DM_PLUGIN_STATUSMESSAGE_H
