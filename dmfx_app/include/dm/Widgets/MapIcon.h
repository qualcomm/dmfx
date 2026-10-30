//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_MAPICON_H
#define DM_WIDGETS_MAPICON_H

#include <QIcon>
#include <QString>

namespace DMFX {

inline QIcon MapIcon(const QString &resourcePath) {
  return QIcon(resourcePath);
}
inline QIcon MapIcon(const char *resourcePath) {
  return QIcon(QString::fromLatin1(resourcePath));
}

} // Namespace DMFX

#endif // DM_WIDGETS_MAPICON_H
