//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_LAYOUT_CONFIGGUIVBOXLAYOUT_H
#define DM_LAYOUT_CONFIGGUIVBOXLAYOUT_H

#include <QVBoxLayout>

namespace DMFX {

class DMFXInfo;
class MapConfig;
class MapOptions;
class ConfigWidget;

class ConfigVBoxLayout : public QVBoxLayout {
public:
  ConfigVBoxLayout() : QVBoxLayout() {}
  virtual ~ConfigVBoxLayout() = default;
};

class ConfigGUIVBoxLayout {
public:
  ConfigGUIVBoxLayout(const MapConfig *, DMFX::DMFXInfo *, MapOptions *,
                      ConfigWidget *)
      : Layout(new ConfigVBoxLayout()) {}

  ~ConfigGUIVBoxLayout() = default;

  bool hasConfigLayout() const { return Layout != nullptr; }
  ConfigVBoxLayout *getConfigLayout() const { return Layout; }

private:
  ConfigVBoxLayout *Layout = nullptr;
};

} // Namespace DMFX

#endif // DM_LAYOUT_CONFIGGUIVBOXLAYOUT_H
