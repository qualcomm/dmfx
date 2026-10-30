//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_MAPLABEL_H
#define DM_WIDGETS_MAPLABEL_H

#include <QLabel>

namespace DMFX {

class MapLabel : public QLabel {
public:
  explicit MapLabel(QWidget *parent = nullptr) : QLabel(parent) {}
  ~MapLabel() override = default;
};

} // Namespace DMFX

#endif // DM_WIDGETS_MAPLABEL_H
