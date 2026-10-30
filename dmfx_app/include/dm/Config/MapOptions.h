//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CONFIG_MAPOPTIONS_H
#define DM_CONFIG_MAPOPTIONS_H

#include <cstdint>
#include <dm/Core/MapData.h>
#include <unordered_map>

class QLocale;

namespace DMFX {

// Class for options management for all graphic elements.
class MapOptions {

  // Flow options for Input Analysis
  enum FlowIndicator {
    FORWARDFLOW = 0,
    BACKFLOW = 1,
  };

  // Theme Options for populating ToolBar
  enum ThemeKind {
    Light = 0,
    Blue = 1,
    Dark = 2,
    Sand = 3,
    NCSBlue = 4, // Natural Color System
    HighContrast = 5,
    Ocean = 6,
    Qt = 7,
  };

  // Animation Options for populating ToolBar
  enum AnimationKind {
    None = 0x0,
    Grids = 0x1,
    Series = 0x2,
    All = 0x3,
  };

public:
  MapOptions();
  virtual ~MapOptions();
  ThemeKind getTheme() const;
  AnimationKind getAnimations() const;
  FlowIndicator getFlowIndicator() const;
  float getPieSize() const;
  int getMaxBarCount() const;
  void setNumericalBaseForAddress(const uint8_t base);
  uint8_t getNumericalBaseForAddress() const;
  void setTreeLineNumbersVisibility(const bool visibility);
  bool getTreeLineNumbersVisibility() const;
  int getPrecision() const;
  void setQCMATMode(const bool qcmatMode);
  bool getQCMATMode() const;
  void setInputFileContributionFlag(const bool flag);
  bool getInputFileContributionFlag() const;
  void setInputFilePathFormatFlag(const bool flag);
  bool getInputFilePathFormatFlag() const;
  void setInputAnalysisFlowIndicatorToForward();
  void setInputAnalysisFlowIndicatorToBackward();
  // Set section based live edge view
  void setSectionsBasedView();
  // Set symbol based live edge view
  void setSymbolsBasedView();
  bool isSectionBasedView();
  bool isSymbolBasedView();
  const std::unordered_map<DMFX::MapData::SectionType, std::string> &
  getColorMap() const;
  const std::string
  getColorStringForSectionType(DMFX::MapData::SectionType type) const;
  void setLocaleUse(const bool flag);
  bool useLocale() const;
  QLocale getLocale() const;

private:
  // GUI Will allow change of themes using a list of available options.
  // Default to Dark Mode.
  ThemeKind currentTheme = Dark;
  // Animations can be changed from GUI.
  // Default to animations ON.
  AnimationKind animations = All;
  // Pie Chart Size
  // Default to 90%
  float pieSize = 0.9;
  // Max Bar Count for Bar/Stacked Bar Charts.
  // Default to 15.
  int maxBarCount = 15;
  // Defaults to base 16.
  uint8_t numericalBaseForAddress = 16;
  // Line number switch for trees.
  bool showTreeLineNumbers = false;
  // Precision value.
  // Default to 2.
  int Precision = 2;
  // QCMAT Mode.
  // If this is TRUE, symbols are used for size calculations, otherwise, input
  // sections are used.
  bool QCMATMode = false;
  // Indicates the forward/backward flow in input analysis
  FlowIndicator InputAnalysisFlowIndicator = FORWARDFLOW;
  // Flag to determine the type(based on contribution) of input files to show in
  // input analysis i.e to show all input files or only the contributing ones
  bool InputFileContributionFlag = true;
  // Flag to determine the type(based on relative or absolute format) of input
  // files to show in input analysis i.e to show all input files in relative
  // paths if true else show absolute paths.
  bool InputFilePathFormatFlag = false;
  // Flag to check for section or symbol based live edge view
  // True means sections based live edge view
  // False means symbols based live edge view
  bool SectionBasedView = false;
  // Color map for legend display of section types
  std::unordered_map<DMFX::MapData::SectionType, std::string> ColorMap;
  // Use Locale Formatting.
  // When true, this shows comma seperated values.
  bool UseLocale = true;
};

} // Namespace DMFX

#endif // DM_CONFIG_MAPOPTIONS_H
