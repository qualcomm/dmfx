//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_WIDGETS_CONFIGWIDGET_H
#define DM_WIDGETS_CONFIGWIDGET_H

#include <QWidget>

namespace DMFX {

class ConfigWidget : public QWidget {
public:
  explicit ConfigWidget(QWidget *parent = nullptr) : QWidget(parent) {}
  ~ConfigWidget() override = default;
};

} // Namespace DMFX

#endif // DM_WIDGETS_CONFIGWIDGET_H
