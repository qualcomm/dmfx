//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//
#include <dm/Config/DMFXContext.h>

using namespace DMFX;

DMFXContext *DMFXContext::DefaultDMFXContext = nullptr;

DMFXContext &DMFXContext::defaultContext() {
  if (DefaultDMFXContext)
    return *DefaultDMFXContext;
  DefaultDMFXContext = new DMFXContext();
  return *DefaultDMFXContext;
}

void DMFXContext::deleteDefaultContext() {
  delete DefaultDMFXContext;
  DefaultDMFXContext = nullptr;
}
