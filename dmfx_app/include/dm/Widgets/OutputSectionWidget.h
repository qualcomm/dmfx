//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_OUTPUTSECTIONWIDGET_H
#define DM_WIDGETS_OUTPUTSECTIONWIDGET_H

#include <QWidget>

namespace DMFX {

class OutputSectionWidget : public QWidget {
public:
  explicit OutputSectionWidget(QWidget *parent = nullptr) : QWidget(parent) {}
  ~OutputSectionWidget() override = default;
};

} // Namespace DMFX

#endif // DM_WIDGETS_OUTPUTSECTIONWIDGET_H
