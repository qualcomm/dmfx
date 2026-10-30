//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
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
