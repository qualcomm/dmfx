//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_OUTPUTSECTIONTABLECONTROL_H
#define DM_WIDGETS_OUTPUTSECTIONTABLECONTROL_H

#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Widgets/MapTableControl.h>

#include <QMetaType>

namespace DMFX {

class OutputSectionTableControl : public MapTableControl {
  Q_OBJECT
public:
  OutputSectionTableControl();
  virtual ~OutputSectionTableControl();
  void emitShowOutputSectionDetails(const uint64_t sectionId);
  void emitShowTrampoline(const uint64_t sectionID);
  void emitClearTrampoline();
  void emitClearRules();
  void emitShowRulesFromBase(const uint64_t sectionID);
  void emitShowRulesFromReferencing(const uint64_t sectionID);
  void emitInputSectionsForBackFlow(
      std::vector<const DMFX::InputSection *> &inputSecs);

Q_SIGNALS:
  void showOutputSectionDetails(const uint64_t sectionId);
  void setInputSectionsFromBackFlow(
      std::vector<const DMFX::InputSection *> &inputSecs);
  void showTrampoline(const uint64_t sectionID);
  void clearTrampoline();
  void showRulesFromBase(const uint64_t sectionID);
  void showRulesFromReferencing(const uint64_t sectionID);
  void clearRules();
};

} // Namespace DMFX

// Qt needs to know about this type because it is used in queued signal/slot
// signatures.
Q_DECLARE_METATYPE(std::vector<const DMFX::InputSection *>)

#endif // DM_WIDGETS_OUTPUTSECTIONTABLECONTROL_H
