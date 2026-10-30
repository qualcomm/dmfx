//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_VIEWLOADINGOVERLAY_H
#define DM_LAYOUT_VIEWLOADINGOVERLAY_H

#include <QPointer>
#include <QWidget>

#include <utility>

class QLabel;
class QTimer;

namespace DMFX {

class MapConfig;

class LoadingSpinnerWidget : public QWidget {
  Q_OBJECT

public:
  explicit LoadingSpinnerWidget(QWidget *parent = nullptr);
  QSize sizeHint() const override;

protected:
  void paintEvent(QPaintEvent *event) override;

private:
  QTimer *Timer = nullptr;
  qreal Angle = 0.0;
};

class ViewLoadingOverlay : public QWidget {
  Q_OBJECT

public:
  explicit ViewLoadingOverlay(QWidget *host, const MapConfig *config);
  void setMapConfig(const MapConfig *config) { Config = config; }

  void begin(const QString &message);
  void end();

  bool isActive() const { return ActiveCount > 0; }

protected:
  bool eventFilter(QObject *watched, QEvent *event) override;

private:
  void syncGeometry();
  void setMessage(const QString &message);
  void bumpHostProperty(const char *name);

  QPointer<QWidget> Host;
  const MapConfig *Config = nullptr;
  QWidget *Card = nullptr;
  LoadingSpinnerWidget *Spinner = nullptr;
  QLabel *Label = nullptr;
  int ActiveCount = 0;
};

class ScopedViewLoading final {
public:
  ScopedViewLoading(QWidget *host, const MapConfig *config,
                    const QString &message);
  ~ScopedViewLoading();

  ScopedViewLoading(const ScopedViewLoading &) = delete;
  ScopedViewLoading &operator=(const ScopedViewLoading &) = delete;

private:
  QPointer<ViewLoadingOverlay> Overlay;
};

ViewLoadingOverlay *ensureViewLoadingOverlay(QWidget *host,
                                             const MapConfig *config);

template <typename Func>
auto withViewLoadingOverlay(QWidget *host, const MapConfig *config,
                            const QString &message, Func &&func)
    -> decltype(std::forward<Func>(func)()) {
  ScopedViewLoading loading(host, config, message);
  return std::forward<Func>(func)();
}

} // namespace DMFX

#endif // DM_LAYOUT_VIEWLOADINGOVERLAY_H
