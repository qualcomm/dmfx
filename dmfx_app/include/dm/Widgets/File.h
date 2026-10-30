//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_FILE_H
#define DM_WIDGETS_FILE_H

#include <QFile>

namespace DMFX {

// Reads Generic Files from GUI
class File : public QFile {
  Q_OBJECT

public:
  File(const QString &name, QObject *parent);
  virtual ~File();
};

} // Namespace DMFX

#endif // DM_WIDGETS_FILE_H