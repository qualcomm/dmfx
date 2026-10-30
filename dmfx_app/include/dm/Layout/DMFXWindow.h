//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_DMFXWINDOW_H
#define DM_LAYOUT_DMFXWINDOW_H

#include <QMainWindow>
#include <dm/Config/MapConfig.h>
namespace DMFX {

class MapConfig;
class DMFXInfo;
class LogProWindow;
class MapData;
class Driver;
class DMFXWindow : public QMainWindow {
  Q_OBJECT

public:
  DMFXWindow(QWidget *parent, const MapConfig *config, DMFX::DMFXInfo *DInfo,
             const DMFX::MapData *mapData);
  virtual void prepareWindow() = 0;
  virtual void showWindow() = 0;
  virtual bool hasWindow() = 0;
  virtual bool validateWindow() = 0;
  virtual ~DMFXWindow();
  const MapConfig *getConfig() { return Config; };
  DMFX::DMFXInfo *getDMFXInfo() { return DMFXInfo; };
  const DMFX::MapData *getMapData() { return MapData; };
  void showPopUpMessages(const std::string msg) const;
  virtual bool hasPaddingTableView() const { return false; }

protected:
  const MapConfig *Config = nullptr;
  DMFX::DMFXInfo *DMFXInfo = nullptr;
  const DMFX::MapData *MapData = nullptr;
  DMFX::LogProWindow *LogProWindow = nullptr;

Q_SIGNALS:
  void quitDMFXSignal();
  void setWaitState();
  void setIdleState();

public Q_SLOTS:
  virtual void open() {}
  virtual bool save() = 0;
  virtual bool toSheets() = 0;
  virtual void showHelp() {}
  // Quit DMFX
  void quitDMFX();
  // toggle visibility of the inference box.
  virtual void toggleInferenceBox() = 0;
  // open preferences page.
  virtual void openPreferences() = 0;
  // open page to show list of unmatched rules.
  virtual void showUnmatchRules() {}
  // open page to show Linker Script Hierarchy.
  virtual void showLinkerScriptHierarchy() {}
  // open page to show padding Table view.
  virtual void showPaddingTableView() {}
  // show all symbols of current output section.
  virtual void openAllOutputSectionSymbols() {}
  // open search page.
  virtual void openSearch() {}
  // open home page by Flavor.
  virtual void openHome(Flavor F) {}
  // open archive usage stacked chart.
  virtual void openArchiveUsage() {}
  // Do filter on rendered items.
  virtual bool doFilter() = 0;
  // Show check boxes for table items
  virtual bool showCheckBoxes() { return true; }
  // Update views as per selected items
  virtual bool showUpdatedView() { return true; }
  // Clear exclude IDs of removed items
  virtual void clearExcludeList() {}
  // Clear selection of items in widgets
  virtual void clearSelection() {}
  // Open JSON info page, containing tables with data coming from a JSON file.
  virtual bool openJSONInfo() { return false; }
  // Show activity log.
  void showActivityLog();
  // Show CREF View.
  virtual bool openCREFView() { return false; }
  // Open Live Edge View.
  virtual bool openLiveEdges() { return false; }
  // Export to Sheets.
  virtual void exportCSV() {}
};

} // Namespace DMFX

#endif // DM_LAYOUT_DMFXWINDOW_H
