//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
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
