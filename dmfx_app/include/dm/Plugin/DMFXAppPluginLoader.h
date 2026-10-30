//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CUSTOMVIEWGENERATOR_DMFXAPPPLUGINLOADER_H
#define DM_CUSTOMVIEWGENERATOR_DMFXAPPPLUGINLOADER_H

#include <QLibrary>
#include <QString>
#include <QStringList>
#include <memory>
#include <utility>
#include <vector>

#include <dm/Plugin/DMFXAppPlugin.h>
#include <dm/Plugin/DMFXAppPluginExport.h>

namespace DMFX {

class DMFX_CUSTOMVIEWGENERATOR_EXPORT DMFXAppPluginLoader {
public:
  DMFXAppPluginLoader() = default;
  ~DMFXAppPluginLoader();
  DMFXAppPluginLoader(const DMFXAppPluginLoader &) = delete;
  DMFXAppPluginLoader &operator=(const DMFXAppPluginLoader &) = delete;

  bool loadPlugins(const QString &path, const QString &options = QString());
  void clear();

  std::vector<DMFXAppPlugin *> plugins() const;
  const QStringList &errors() const { return LoadErrors; }

private:
  struct LoadedPlugin {
    LoadedPlugin(std::unique_ptr<QLibrary> library, DMFXAppPlugin *plugin,
                 DestroyDMFXAppPluginFn destroyPlugin)
        : Library(std::move(library)), Plugin(plugin),
          DestroyPlugin(destroyPlugin) {}
    LoadedPlugin(const LoadedPlugin &) = delete;
    LoadedPlugin &operator=(const LoadedPlugin &) = delete;
    LoadedPlugin(LoadedPlugin &&) noexcept = default;
    LoadedPlugin &operator=(LoadedPlugin &&) noexcept = default;

    std::unique_ptr<QLibrary> Library;
    DMFXAppPlugin *Plugin = nullptr;
    DestroyDMFXAppPluginFn DestroyPlugin = nullptr;
  };

  bool loadPluginFile(const QString &path, const QString &options);
  bool isLibraryFile(const QString &path) const;

  std::vector<LoadedPlugin> LoadedPlugins;
  QStringList LoadErrors;
};

} // namespace DMFX

#endif // DM_CUSTOMVIEWGENERATOR_DMFXAPPPLUGINLOADER_H
