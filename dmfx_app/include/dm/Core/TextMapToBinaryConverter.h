//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CORE_TEXTMAPTOBINARYCONVERTER_H
#define DM_CORE_TEXTMAPTOBINARYCONVERTER_H

#include <dmfx_schema/DMFXBinarySchema.h>

#include <iosfwd>
#include <string>
#include <vector>

namespace DMFX {

/// Converts the stable, tab-delimited records emitted by ELD's
/// TextLayoutPrinter into the shared DMFX Bitsery schema.
class TextMapToBinaryConverter {
public:
  using MapFile = BinarySchema::MapFile;
  enum class InputFormat { EldText, GnuLdBfdMap };

  /// Parse a text map. Returns false and describes the first error in
  /// errorMessage. Unknown informational lines are intentionally ignored.
  bool parse(std::istream &input, MapFile &mapFile, std::string &errorMessage,
             InputFormat format = InputFormat::EldText);

  /// Parse textMapPath and write the corresponding .map.bin file.
  /// If binaryMapPath is empty, an output path is derived from textMapPath.
  bool convert(const std::string &textMapPath, std::string &binaryMapPath,
               std::string &errorMessage,
               InputFormat format = InputFormat::EldText);

  /// Informational diagnostics for schema fields that the text format cannot
  /// provide and that were therefore left empty/defaulted.
  const std::vector<std::string> &informationalMessages() const;

  static std::string outputPathFor(const std::string &textMapPath);

private:
  std::vector<std::string> InformationalMessages;
};

} // namespace DMFX

#endif // DM_CORE_TEXTMAPTOBINARYCONVERTER_H
