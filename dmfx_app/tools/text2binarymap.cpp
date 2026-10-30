//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include "text2binarymap.h"

#include <dm/Core/TextMapToBinaryConverter.h>
#include <dm/Support/Logger.h>

#include <iostream>
#include <string>

using namespace DMFX;

namespace {

constexpr const char *usage =
    "Usage: text2binarymap [--text-map <path> | --gnu-map <path>] "
    "[-o <path>]\n";

} // namespace

namespace {

const char *optionFor(MapInputFormat inputFormat) {
  return inputFormat == MapInputFormat::GnuLdBfd ? "--gnu-map" : "--text-map";
}

void logToolError(
    const std::string &code, const std::string &message,
    const std::vector<DMFX::Logger::DiagnosticField> &fields = {}) {
  DMFX::Logger logger;
  logger.CriticalDiagnostic(code, message, fields);
}

} // namespace

bool createBinaryMap(const std::string &textMapPath, std::string &binaryMapPath,
                     std::ostream &diagnostics, MapInputFormat inputFormat) {
  TextMapToBinaryConverter converter;
  std::string errorMessage;
  const auto converterFormat =
      inputFormat == MapInputFormat::GnuLdBfd
          ? TextMapToBinaryConverter::InputFormat::GnuLdBfdMap
          : TextMapToBinaryConverter::InputFormat::EldText;
  if (!converter.convert(textMapPath, binaryMapPath, errorMessage,
                         converterFormat)) {
    logToolError("MapConversionFailed", "Failed to convert map.",
                 {{"option", optionFor(inputFormat)},
                  {"path", textMapPath},
                  {"reason", errorMessage}});
    return false;
  }

  for (const auto &message : converter.informationalMessages())
    diagnostics << "Info: " << message << "\n";
  return true;
}

int runText2BinaryMap(int argc, char **argv, std::ostream &output,
                      std::ostream &error) {
  std::string textMapPath;
  std::string gnuMapPath;
  std::string binaryMapPath;

  for (int argIndex = 1; argIndex < argc; ++argIndex) {
    const std::string arg(argv[argIndex]);
    if (arg == "-h" || arg == "--help") {
      output << usage;
      output << "Options:\n";
      output << "  --text-map <path>  Convert an ELD text map to a .map.bin "
                "file.\n";
      output << "  --gnu-map <path>   Convert a GNU ld.bfd map to a .map.bin "
                "file.\n";
      output << "  -o, --output <path>  Write the binary map to <path>.\n";
      return 0;
    }

    if (arg == "--text-map") {
      if (argIndex + 1 >= argc) {
        logToolError("CommandLineMissingValue",
                     "Missing value for command-line option.",
                     {{"option", "--text-map"}});
        return 2;
      }
      textMapPath = argv[++argIndex];
      continue;
    }

    if (arg == "--gnu-map") {
      if (argIndex + 1 >= argc) {
        logToolError("CommandLineMissingValue",
                     "Missing value for command-line option.",
                     {{"option", "--gnu-map"}});
        return 2;
      }
      gnuMapPath = argv[++argIndex];
      continue;
    }

    if (arg == "-o" || arg == "--output") {
      if (argIndex + 1 >= argc) {
        logToolError("CommandLineMissingValue",
                     "Missing value for command-line option.",
                     {{"option", arg}});
        return 2;
      }
      binaryMapPath = argv[++argIndex];
      continue;
    }

    logToolError("CommandLineUnknownOption", "Unknown command-line option.",
                 {{"option", arg}});
    error << usage;
    return 2;
  }

  if (textMapPath.empty() && gnuMapPath.empty()) {
    logToolError("CommandLineInputRequired", "Provide a text-map input option.",
                 {{"options", "--text-map, --gnu-map"}});
    error << usage;
    return 2;
  }

  if (!textMapPath.empty() && !gnuMapPath.empty()) {
    logToolError("CommandLineMutuallyExclusive",
                 "Input options are mutually exclusive.",
                 {{"options", "--text-map, --gnu-map"}});
    return 2;
  }

  const std::string &inputMapPath =
      !textMapPath.empty() ? textMapPath : gnuMapPath;
  const MapInputFormat inputFormat =
      !textMapPath.empty() ? MapInputFormat::EldText : MapInputFormat::GnuLdBfd;

  if (!createBinaryMap(inputMapPath, binaryMapPath, error, inputFormat))
    return 1;

  output << binaryMapPath << "\n";
  return 0;
}
