//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QLocale>
#include <dm/Config/MapConfig.h>
#include <dm/Config/MapOptions.h>

using namespace DMFX;

MapOptions::MapOptions() {
  ColorMap = {{DMFX::MapData::Code, "lightgreen"},
              {DMFX::MapData::Data, "skyblue"},
              {DMFX::MapData::BSS, "#d6d5d5"} /*Grey color*/,
              {DMFX::MapData::ReadOnly, "#f5bf89"} /*light orange*/,
              {DMFX::MapData::Debug, "white"},
              {DMFX::MapData::NoAlloc, "white"},
              {DMFX::MapData::Ignore, "white"}};
}

MapOptions::~MapOptions() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying MapOptions\n";
#endif
}

const std::string MapOptions::getColorStringForSectionType(
    DMFX::MapData::SectionType type) const {
  if (ColorMap.count(type))
    return ColorMap.at(type);
  return ColorMap.at(DMFX::MapData::Ignore);
}

const std::unordered_map<DMFX::MapData::SectionType, std::string> &
MapOptions::getColorMap() const {
  return ColorMap;
}

bool MapOptions::isSectionBasedView() { return SectionBasedView; }

bool MapOptions::isSymbolBasedView() { return !SectionBasedView; }

void MapOptions::setSectionsBasedView() { SectionBasedView = true; }

void MapOptions::setSymbolsBasedView() { SectionBasedView = false; }

MapOptions::ThemeKind MapOptions::getTheme() const { return currentTheme; }

void MapOptions::setInputAnalysisFlowIndicatorToForward() {
  InputAnalysisFlowIndicator = FORWARDFLOW;
}

void MapOptions::setInputAnalysisFlowIndicatorToBackward() {
  InputAnalysisFlowIndicator = BACKFLOW;
}

MapOptions::AnimationKind MapOptions::getAnimations() const {
  return animations;
}

void MapOptions::setInputFileContributionFlag(const bool flag) {
  InputFileContributionFlag = flag;
}

bool MapOptions::getInputFileContributionFlag() const {
  return InputFileContributionFlag;
}

void MapOptions::setInputFilePathFormatFlag(const bool flag) {
  InputFilePathFormatFlag = flag;
}

bool MapOptions::getInputFilePathFormatFlag() const {
  return InputFilePathFormatFlag;
}

MapOptions::FlowIndicator MapOptions::getFlowIndicator() const {
  return InputAnalysisFlowIndicator;
}

float MapOptions::getPieSize() const { return pieSize; }

int MapOptions::getMaxBarCount() const { return maxBarCount; }

void MapOptions::setNumericalBaseForAddress(const uint8_t base) {
  numericalBaseForAddress = base;
}

uint8_t MapOptions::getNumericalBaseForAddress() const {
  return numericalBaseForAddress;
}

void MapOptions::setTreeLineNumbersVisibility(const bool visibility) {
  showTreeLineNumbers = visibility;
}

bool MapOptions::getTreeLineNumbersVisibility() const {
  return showTreeLineNumbers;
}

int MapOptions::getPrecision() const { return Precision; }

void MapOptions::setQCMATMode(const bool qcmatMode) { QCMATMode = qcmatMode; }

bool MapOptions::getQCMATMode() const { return QCMATMode; }

void MapOptions::setLocaleUse(const bool flag) { UseLocale = flag; }

bool MapOptions::useLocale() const { return UseLocale; }

QLocale MapOptions::getLocale() const { return QLocale::system(); }
