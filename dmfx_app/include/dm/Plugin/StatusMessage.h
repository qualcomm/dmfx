//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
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
