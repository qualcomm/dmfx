//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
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
