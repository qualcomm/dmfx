//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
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
