//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_PLUGIN_DMFXAPPPLUGINEXPORT_H
#define DM_PLUGIN_DMFXAPPPLUGINEXPORT_H

#if defined(_WIN32)
#if defined(DMFX_CUSTOMVIEWGENERATOR_LIBRARY)
#define DMFX_CUSTOMVIEWGENERATOR_EXPORT __declspec(dllexport)
#else
#define DMFX_CUSTOMVIEWGENERATOR_EXPORT __declspec(dllimport)
#endif
#define DMFX_APP_PLUGIN_FACTORY_EXPORT __declspec(dllexport)
#else
#define DMFX_CUSTOMVIEWGENERATOR_EXPORT __attribute__((visibility("default")))
#define DMFX_APP_PLUGIN_FACTORY_EXPORT __attribute__((visibility("default")))
#endif

#endif // DM_PLUGIN_DMFXAPPPLUGINEXPORT_H
