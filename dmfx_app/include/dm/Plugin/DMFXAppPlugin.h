//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CUSTOMVIEWGENERATOR_DMFXAPPPLUGIN_H
#define DM_CUSTOMVIEWGENERATOR_DMFXAPPPLUGIN_H

#include <QString>
#include <QStringList>
#include <dm/Plugin/DMFXAppPluginExport.h>
#include <dm/Plugin/StatusMessage.h>

class QWidget;
class QTableWidget;

namespace DMFX {

class MapConfig;

class DMFX_CUSTOMVIEWGENERATOR_EXPORT DMFXAppPlugin {
public:
  explicit DMFXAppPlugin(const QString &name);
  virtual ~DMFXAppPlugin();

  QString GetName() const { return PluginName; }
  virtual QString GetTitle() const { return PluginName; }

  virtual void Init(const QString &options) {}
  virtual void Destroy() {}

  virtual QWidget *CreateView(const MapConfig *config,
                              QWidget *parent = nullptr) = 0;

  // Generic helpers for manipulating any view a plugin (or app code)
  // returned from CreateView, regardless of how that view was built.

  static QString GetViewTitle(const QWidget *view);
  static void SetViewTitle(QWidget *view, const QString &title);

  // Shows/clears a message on the status bar of the view's owning window.
  // Uses DMFXStatusBar's severity-aware styling when the window has one
  // (e.g. via DMFXStatusBar::enable()), otherwise falls back to the plain
  // QStatusBar the window already has (or lazily creates).
  static void ShowStatusMessage(
      QWidget *view, const QString &message,
      StatusMessageSeverity severity = StatusMessageSeverity::Info);
  static void ClearStatusMessage(QWidget *view);

  // Table row/cell mutation. An empty tableName selects the first
  // QTableWidget found in the view; a non-empty one selects by
  // QObject::objectName(). Returns -1/false/empty QString on failure (no
  // matching table, or out-of-range row/column).
  static int AddTableRow(QWidget *view, const QStringList &values,
                         const QString &tableName = QString(), int row = -1);
  static bool RemoveTableRow(QWidget *view, int row,
                             const QString &tableName = QString());
  static bool SetTableCellText(QWidget *view, int row, int column,
                               const QString &text,
                               const QString &tableName = QString());
  static QString GetTableCellText(QWidget *view, int row, int column,
                                  const QString &tableName = QString());

private:
  static QTableWidget *FindTable(QWidget *view, const QString &tableName);

  QString PluginName;
};

using CreateDMFXAppPluginFn = DMFXAppPlugin *(*)();
using DestroyDMFXAppPluginFn = void (*)(DMFXAppPlugin *);

} // namespace DMFX

#define DMFX_DECLARE_APP_PLUGIN(PluginClass)                                   \
  extern "C" DMFX_APP_PLUGIN_FACTORY_EXPORT DMFX::DMFXAppPlugin *              \
  CreateDMFXAppPlugin() {                                                      \
    return new PluginClass();                                                  \
  }                                                                            \
  extern "C" DMFX_APP_PLUGIN_FACTORY_EXPORT void DestroyDMFXAppPlugin(         \
      DMFX::DMFXAppPlugin *plugin) {                                           \
    delete plugin;                                                             \
  }

#endif // DM_CUSTOMVIEWGENERATOR_DMFXAPPPLUGIN_H
