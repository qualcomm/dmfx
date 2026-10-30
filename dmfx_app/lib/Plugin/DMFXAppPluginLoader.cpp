//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Plugin/DMFXAppPluginLoader.h>

#include <QDir>
#include <QFileInfo>
#include <QLibrary>

using namespace DMFX;

DMFXAppPluginLoader::~DMFXAppPluginLoader() { clear(); }

bool DMFXAppPluginLoader::loadPlugins(const QString &path,
                                      const QString &options) {
  LoadErrors.clear();
  QFileInfo pathInfo(path);
  if (!pathInfo.exists()) {
    LoadErrors.append(QString("Plugin path does not exist: %1").arg(path));
    return false;
  }

  bool loadedAny = false;
  if (pathInfo.isDir()) {
    QDir dir(path);
    const QFileInfoList entries =
        dir.entryInfoList(QDir::Files | QDir::Readable, QDir::Name);
    for (const QFileInfo &entry : entries) {
      if (!isLibraryFile(entry.absoluteFilePath()))
        continue;
      loadedAny |= loadPluginFile(entry.absoluteFilePath(), options);
    }
  } else if (pathInfo.isFile()) {
    if (!isLibraryFile(pathInfo.absoluteFilePath())) {
      LoadErrors.append(QString("Plugin file has unsupported extension: %1")
                            .arg(pathInfo.absoluteFilePath()));
      return false;
    }
    loadedAny = loadPluginFile(pathInfo.absoluteFilePath(), options);
  }

  if (!loadedAny && LoadErrors.isEmpty())
    LoadErrors.append(QString("No DMFX app plugins found in: %1").arg(path));
  return loadedAny;
}

void DMFXAppPluginLoader::clear() {
  for (auto it = LoadedPlugins.rbegin(); it != LoadedPlugins.rend(); ++it) {
    if (it->Plugin) {
      it->Plugin->Destroy();
      if (it->DestroyPlugin)
        it->DestroyPlugin(it->Plugin);
      else
        delete it->Plugin;
      it->Plugin = nullptr;
    }
    if (it->Library)
      it->Library->unload();
  }
  LoadedPlugins.clear();
}

std::vector<DMFXAppPlugin *> DMFXAppPluginLoader::plugins() const {
  std::vector<DMFXAppPlugin *> result;
  for (const LoadedPlugin &loadedPlugin : LoadedPlugins)
    result.push_back(loadedPlugin.Plugin);
  return result;
}

bool DMFXAppPluginLoader::loadPluginFile(const QString &path,
                                         const QString &options) {
  auto library = std::make_unique<QLibrary>(path);
  if (!library->load()) {
    LoadErrors.append(QString("Unable to load plugin %1: %2")
                          .arg(path, library->errorString()));
    return false;
  }

  auto createPlugin = reinterpret_cast<CreateDMFXAppPluginFn>(
      library->resolve("CreateDMFXAppPlugin"));
  auto destroyPlugin = reinterpret_cast<DestroyDMFXAppPluginFn>(
      library->resolve("DestroyDMFXAppPlugin"));

  if (!createPlugin || !destroyPlugin) {
    LoadErrors.append(
        QString("Plugin %1 does not export DMFX app factory").arg(path));
    library->unload();
    return false;
  }

  DMFXAppPlugin *plugin = createPlugin();
  if (!plugin) {
    LoadErrors.append(
        QString("Plugin %1 returned a null plugin instance").arg(path));
    library->unload();
    return false;
  }

  plugin->Init(options);
  LoadedPlugins.emplace_back(std::move(library), plugin, destroyPlugin);
  return true;
}

bool DMFXAppPluginLoader::isLibraryFile(const QString &path) const {
#if defined(_WIN32)
  return path.endsWith(".dll", Qt::CaseInsensitive);
#elif defined(__APPLE__)
  return path.endsWith(".dylib", Qt::CaseInsensitive) ||
         path.endsWith(".so", Qt::CaseInsensitive);
#else
  return path.endsWith(".so", Qt::CaseInsensitive);
#endif
}
