//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_LINKERSCRIPTFILEWINDOW_H
#define DM_LAYOUT_LINKERSCRIPTFILEWINDOW_H

#include <dm/Layout/DMFXWindow.h>
#include <memory>

class QString;
class QCheckBox;
class QLineEdit;
class QPushButton;
class QToolBar;

namespace DMFX {

class LinkerScriptFileGridLayout;

class LinkerScriptFileWindow : public DMFXWindow {
  Q_OBJECT

public:
  LinkerScriptFileWindow(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                         const DMFX::MapData *mapData,
                         QWidget *parent = nullptr);
  ~LinkerScriptFileWindow() override;

  void prepareWindow() override;
  void showWindow() override;
  bool hasWindow() override;
  bool validateWindow() override;

  QString dumpTreeForTesting() const;
  bool clickTreePathForTesting(const QString &path);
  QString displayedContentsForTesting() const;
  bool contentsViewIsReadOnlyForTesting() const;

public Q_SLOTS:
  bool save() override { return false; }
  bool toSheets() override { return false; }
  void toggleInferenceBox() override {}
  void openPreferences() override {}
  bool doFilter() override { return false; }

private:
  void configure();
  void searchContents();
  void resetSearchHighlights();

  std::unique_ptr<LinkerScriptFileGridLayout> GridLayout;
  QToolBar *Toolbar = nullptr;
  QLineEdit *SearchInput = nullptr;
  QCheckBox *RegexCheckbox = nullptr;
  QPushButton *SearchButton = nullptr;
  QPushButton *ResetButton = nullptr;
  bool WindowInitialized = false;
};

} // namespace DMFX

#endif // DM_LAYOUT_LINKERSCRIPTFILEWINDOW_H
