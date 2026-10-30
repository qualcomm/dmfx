//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_SUPPORT_UTIL_H
#define DM_SUPPORT_UTIL_H

#include <QRegularExpression>
#include <QString>
#include <Qt>
#include <sstream>
#include <vector>

// Macro to add DMFXWaitToIdle spinner using unique pointer
#define AddWaitSpinner(msg, config)                                            \
  std::unique_ptr<DMFXWaitToIdle> wToi =                                       \
      std::make_unique<DMFXWaitToIdle>(msg, config);

namespace DMFX {

class MapTableView;
class MapPieSeries;
class DMFXInfo;
class MapOptions;
struct Util {
  enum class SizeUnit : uint64_t {
    Bytes = 1,
    KB = 1024,
    MB = 1024 * 1024,
    GB = 1024ULL * 1024 * 1024,
    TB = 1024ULL * 1024 * 1024 * 1024,
  };

  enum SearchMatchMode : uint8_t {
    Substring = 0,
    Wildcard = 1,
    Regex = 2,
  };
  // Compile once per filter pass, not once per cell. Instances own their
  // pattern and have no shared mutable cache or MapData dependency.
  // Construct a new instance for each search so changed patterns and case
  // sensitivity cannot reuse stale settings from a previous filter.
  class PatternMatcher {
  public:
    PatternMatcher(const QString &pattern, SearchMatchMode mode,
                   Qt::CaseSensitivity caseSensitivity);
    bool matches(const QString &value) const;
    bool matchesRow(const MapTableView *table, int row, int firstColumn = 0,
                    int lastColumn = -1) const;

  private:
    QString Pattern;
    SearchMatchMode Mode;
    Qt::CaseSensitivity CaseSensitivity;
    QRegularExpression Expression;
  };
  // Various Numerical Base.
  enum Base : uint8_t {
    Hex = 16, /* Hexadecimal */
    Dec = 10, /* Decimal */
    Oct = 8,  /* Octal */
  };
  static std::string toHex(uint64_t Num);
  static std::string numToString(uint64_t Num, Base bs = Base::Hex);
  static Base getBaseFromInt(uint8_t base);
  static bool wildcardFilter(const std::string &baseString,
                             const std::string &matchPattern);
  static std::string join(std::vector<std::string> const &strings,
                          std::string delim);
  static QString normalizedInputPath(QString archive, QString object);
  // Emit CSV From Table.
  // Table Cells are used to prepare comma separated values that are emitted to
  // file on disk.
  static std::pair<bool, QString>
  emitCSV(MapTableView *table,
          /*CSV File Name*/ const QString &FileName, DMFXInfo *DInfo);
  // Emit CSV From Pie Chart.
  static bool emitCSV(MapPieSeries *pie, const QString &title,
                      /*CSV File Name*/ const QString &FileName,
                      DMFXInfo *DInfo);
  static bool matchesPattern(const QString &baseString, const QString &pattern,
                             SearchMatchMode mode,
                             Qt::CaseSensitivity caseSensitivity);
  static bool matchesPattern(const std::string &baseString,
                             const std::string &pattern, SearchMatchMode mode,
                             Qt::CaseSensitivity caseSensitivity);
  static bool tableRowMatches(const MapTableView *table, int row,
                              const QString &pattern, SearchMatchMode mode,
                              Qt::CaseSensitivity caseSensitivity,
                              int firstColumn = 0, int lastColumn = -1);
  static SizeUnit getSizeUnit(const std::vector<uint64_t> &values);
  static QString getSizeUnitName(SizeUnit unit);
  static QString getSizeHeader(const QString &label, SizeUnit unit);
  static QString formatSize(uint64_t bytes, SizeUnit unit,
                            const MapOptions *options = nullptr);
  static QString formatSizeDelta(uint64_t oldBytes, uint64_t newBytes,
                                 SizeUnit unit,
                                 const MapOptions *options = nullptr);
  static QString formatExactBytes(uint64_t bytes,
                                  const MapOptions *options = nullptr);
  static bool isInternalInputFile(const std::string &input);
};
} // Namespace DMFX

#endif // DM_SUPPORT_UTIL_H
