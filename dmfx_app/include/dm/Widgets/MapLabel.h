//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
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
