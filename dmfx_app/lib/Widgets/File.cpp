//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Config/MapConfig.h>
#include <dm/Widgets/File.h>

using namespace DMFX;

File::File(const QString &name, QObject *parent) : QFile(name, parent) {}

File::~File() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying File"
            << "\n";
#endif
}

#include <dm/Widgets/moc_File.cpp>