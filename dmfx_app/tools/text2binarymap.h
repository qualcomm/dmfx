//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DMFX_APP_TOOLS_TEXT2BINARYMAP_H
#define DMFX_APP_TOOLS_TEXT2BINARYMAP_H

#include <iosfwd>
#include <string>

enum class MapInputFormat { EldText, GnuLdBfd };

bool createBinaryMap(const std::string &textMapPath, std::string &binaryMapPath,
                     std::ostream &diagnostics,
                     MapInputFormat inputFormat = MapInputFormat::EldText);

int runText2BinaryMap(int argc, char **argv, std::ostream &output,
                      std::ostream &error);

#endif // DMFX_APP_TOOLS_TEXT2BINARYMAP_H
