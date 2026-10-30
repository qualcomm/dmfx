//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_SUPPORT_DMFX_LOGGING_CATEGORIES_H
#define DM_SUPPORT_DMFX_LOGGING_CATEGORIES_H

#include <QLoggingCategory>

namespace DMFX {

// Categories to log a message for specific type.

// Log category for debug.
Q_DECLARE_LOGGING_CATEGORY(logDebug)
// Log category for info.
Q_DECLARE_LOGGING_CATEGORY(logInfo)
// Log category for warning.
Q_DECLARE_LOGGING_CATEGORY(logWarning)
// Log category for critical.
Q_DECLARE_LOGGING_CATEGORY(logCritical)

} // Namespace DMFX

#endif // DM_SUPPORT_DMFX_LOGGING_CATEGORIES_H