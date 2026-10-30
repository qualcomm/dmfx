//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_WIDGETS_CLOSABLEHEADERVIEW_H
#define DM_WIDGETS_CLOSABLEHEADERVIEW_H

#include <QHeaderView>

namespace DMFX {

class ClosableHeaderView : public QHeaderView {
  Q_OBJECT

public:
  explicit ClosableHeaderView(Qt::Orientation orientation,
                              QWidget *parent = nullptr);
  ~ClosableHeaderView() override = default;

protected:
  void paintSection(QPainter *painter, const QRect &rect,
                    int logicalIndex) const override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void leaveEvent(QEvent *event) override;
  bool viewportEvent(QEvent *event) override;

Q_SIGNALS:
  void sectionCloseClicked(int logicalIndex);

private:
  QRect closeBtnRect(const QRect &sectionRect) const;

  int HoveredSection = -1;
  bool HoverOnCloseBtn = false;
  static constexpr int BtnSize = 14;
  static constexpr int BtnMargin = 3;
};

} // Namespace DMFX

#endif // DM_WIDGETS_CLOSABLEHEADERVIEW_H
