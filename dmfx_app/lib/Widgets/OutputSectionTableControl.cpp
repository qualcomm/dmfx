//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#include <dm/Widgets/OutputSectionTableControl.h>

using namespace DMFX;

OutputSectionTableControl::OutputSectionTableControl() : MapTableControl() {}

OutputSectionTableControl::~OutputSectionTableControl() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying OutputSectionTableControl"
            << "\n";
#endif
}

void OutputSectionTableControl::emitShowOutputSectionDetails(
    const uint64_t sectionId) {
  emit showOutputSectionDetails(sectionId);
}

void OutputSectionTableControl::emitInputSectionsForBackFlow(
    std::vector<const DMFX::InputSection *> &inputSecs) {
  emit setInputSectionsFromBackFlow(inputSecs);
}

void OutputSectionTableControl::emitShowTrampoline(const uint64_t sectionID) {
  emit showTrampoline(sectionID);
}

void OutputSectionTableControl::emitClearTrampoline() {
  emit clearTrampoline();
}

void OutputSectionTableControl::emitShowRulesFromBase(
    const uint64_t sectionID) {
  emit showRulesFromBase(sectionID);
}

void OutputSectionTableControl::emitShowRulesFromReferencing(
    const uint64_t sectionID) {
  emit showRulesFromReferencing(sectionID);
}

void OutputSectionTableControl::emitClearRules() { emit clearRules(); }

#include <dm/Widgets/moc_OutputSectionTableControl.cpp>