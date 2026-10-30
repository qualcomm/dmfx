//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QFile>
#include <QFileInfo>
#include <QMessageBox>
#include <QRegularExpression>
#include <QTextStream>
#include <algorithm>
#include <dm/Charts/MapPieSeries.h>
#include <dm/Config/MapOptions.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Support/Logger.h>
#include <dm/Support/Util.h>
#include <dm/Widgets/MapTableView.h>
#include <iostream>
#include <limits>
#include <numeric>
using namespace DMFX;

namespace {

QString formatInteger(uint64_t value, const MapOptions *options) {
  if (options && options->useLocale())
    return options->getLocale().toString(static_cast<qulonglong>(value));
  return QString::number(static_cast<qulonglong>(value));
}

QString formatDecimal(double value, const MapOptions *options) {
  const int precision = options ? options->getPrecision() : 2;
  QString formatted = options && options->useLocale()
                          ? options->getLocale().toString(value, 'f', precision)
                          : QString::number(value, 'f', precision);
  const QString decimalPoint = options && options->useLocale()
                                   ? options->getLocale().decimalPoint()
                                   : QStringLiteral(".");
  if (formatted.contains(decimalPoint)) {
    while (formatted.endsWith(QLatin1Char('0')))
      formatted.chop(1);
    if (formatted.endsWith(decimalPoint))
      formatted.chop(decimalPoint.size());
  }
  return formatted;
}

} // namespace

QString Util::normalizedInputPath(QString archive, QString object) {
  archive.replace(QLatin1Char('\\'), QLatin1Char('/'));
  object.replace(QLatin1Char('\\'), QLatin1Char('/'));
  if (!archive.isEmpty() && object.startsWith(QLatin1Char('/')))
    object = object.mid(object.lastIndexOf(QLatin1Char('/')) + 1);
  const auto normalizeParts = [](const QString &path) {
    QStringList parts;
    for (const auto &part : path.split(QLatin1Char('/'), Qt::SkipEmptyParts)) {
      if (part == QStringLiteral("."))
        continue;
      if (part == QStringLiteral("..")) {
        if (!parts.isEmpty() && !parts.last().endsWith(QLatin1Char(':')))
          parts.removeLast();
      } else {
        parts.push_back(part);
      }
    }
    return parts;
  };
  QStringList parts = normalizeParts(archive);
  parts.append(normalizeParts(object));
  return parts.isEmpty() ? QString()
                         : QLatin1Char('/') + parts.join(QLatin1Char('/'));
}

std::pair<bool, QString>
Util::emitCSV(MapTableView *table, const QString &FileName, DMFXInfo *DInfo) {
  // Create CSV File From Table Cells.
  QFile CSV(FileName);
  QFileInfo info(CSV);
  if (!CSV.open(QIODevice::WriteOnly | QIODevice::Text)) {
    if (DInfo && DInfo->getLogger()) {
      DInfo->getLogger()->CriticalDiagnostic(
          "CSVWriteOpenFailed", "Failed to open CSV file for writing.",
          {{"path", FileName.toStdString()},
           {"reason", CSV.errorString().toStdString()}});
    }
    QMessageBox msg;
    msg.setText("CSV Emit Error: " + CSV.errorString());
    msg.exec();
    return std::make_pair(false, info.absolutePath());
  }
  QTextStream out(&CSV);
  // Get headers.horizontalHeaderItem
  const int columnCount = table->columnCount();
  for (int i = 0; i < columnCount; ++i) {
    out << table->horizontalHeaderItem(i)->text();
    if (i != columnCount - 1)
      out << ",";
  }
  // End Header Line.
  out << "\n";
  // Get Cells.
  const int rowCount = table->rowCount();
  for (int i = 0; i < rowCount; ++i) {
    for (int j = 0; j < columnCount; ++j) {
      out << table->item(i, j)->text();
      if (j != columnCount - 1)
        out << ",";
    }
    out << "\n";
  }
  CSV.close();
  return std::make_pair(true, info.absolutePath());
}

bool Util::emitCSV(MapPieSeries *pie, const QString &title,
                   const QString &FileName, DMFXInfo *DInfo) {
  // Create CSV File From Table Cells.
  QFile CSV(FileName);
  if (!CSV.open(QIODevice::WriteOnly | QIODevice::Text)) {
    if (DInfo && DInfo->getLogger()) {
      DInfo->getLogger()->CriticalDiagnostic(
          "CSVWriteOpenFailed", "Failed to open CSV file for writing.",
          {{"path", FileName.toStdString()},
           {"reason", CSV.errorString().toStdString()}});
    }
    QMessageBox msg;
    msg.setText("CSV Emit Error: " + CSV.errorString());
    msg.exec();
    return false;
  }
  QTextStream out(&CSV);
  // Get title. Size in label is rounded to nearest unit. Second column has
  // exact size in bytes.
  out << title << ","
      << "Size (Bytes)";
  // End title.
  out << "\n";
  // Get Slices.
  for (auto *slice : pie->slices())
    out << slice->label() << "," << slice->value() << "\n";
  CSV.close();
  return true;
}

std::string Util::toHex(uint64_t Num) {
  std::stringstream ss;
  ss << "0x" << std::hex << Num;
  return ss.str();
}

bool Util::isInternalInputFile(const std::string &input) {
  return input.find(".") == std::string::npos;
}

std::string Util::numToString(uint64_t Num, Base base) {
  std::stringstream result;
  switch (base) {
  case Base::Dec:
    result << std::dec << Num;
    break;
  case Base::Oct:
    result << "0o" << std::oct << Num;
    break;
  default:
    result << "0x" << std::hex << Num;
  }
  return result.str();
}

Util::Base Util::getBaseFromInt(uint8_t base) {
  switch (base) {
  case 10:
    return Base::Dec;
    break;
  case 8:
    return Base::Oct;
    break;
  default:
    return Base::Hex;
  }
}

bool Util::wildcardFilter(const std::string &baseString,
                          const std::string &matchPattern) {
  return matchesPattern(baseString, matchPattern, SearchMatchMode::Wildcard,
                        Qt::CaseSensitive);
}

Util::PatternMatcher::PatternMatcher(const QString &pattern,
                                     SearchMatchMode mode,
                                     Qt::CaseSensitivity caseSensitivity)
    : Pattern(pattern), Mode(mode), CaseSensitivity(caseSensitivity) {
  // Prepare one expression for reuse by all rows and cells in this pass.
  // Empty patterns match everything; substring mode needs no conversion.
  if (Pattern.isEmpty())
    return;
  switch (Mode) {
  case SearchMatchMode::Regex: {
    QRegularExpression::PatternOptions options =
        QRegularExpression::NoPatternOption;
    if (CaseSensitivity == Qt::CaseInsensitive)
      options |= QRegularExpression::CaseInsensitiveOption;
    Expression = QRegularExpression(Pattern, options);
    break;
  }
  case SearchMatchMode::Wildcard: {
    // Retain Qt's existing wildcard conversion, including path semantics.
    Expression = QRegularExpression::fromWildcard(
        Pattern, CaseSensitivity,
        QRegularExpression::DefaultWildcardConversion);
    break;
  }
  case SearchMatchMode::Substring:
  default:
    break;
  }
}

bool Util::PatternMatcher::matches(const QString &value) const {
  if (Pattern.isEmpty())
    return true;
  if (Mode != SearchMatchMode::Regex && Mode != SearchMatchMode::Wildcard)
    return value.contains(Pattern, CaseSensitivity);
  // Invalid expressions reject matches, just as the original filter did.
  return Expression.isValid() && Expression.match(value).hasMatch();
}

bool Util::matchesPattern(const QString &baseString, const QString &pattern,
                          SearchMatchMode mode,
                          Qt::CaseSensitivity caseSensitivity) {
  // Keep one-off substring checks on the original fast path, including trees.
  if (mode != SearchMatchMode::Regex && mode != SearchMatchMode::Wildcard)
    return baseString.contains(pattern, caseSensitivity);
  // Compatibility helper for one-off checks; filter loops retain a matcher
  // instead of calling this helper separately for every cell.
  return PatternMatcher(pattern, mode, caseSensitivity).matches(baseString);
}

bool Util::matchesPattern(const std::string &baseString,
                          const std::string &pattern, SearchMatchMode mode,
                          Qt::CaseSensitivity caseSensitivity) {
  return matchesPattern(QString::fromStdString(baseString),
                        QString::fromStdString(pattern), mode, caseSensitivity);
}

bool Util::tableRowMatches(const MapTableView *table, int row,
                           const QString &pattern, SearchMatchMode mode,
                           Qt::CaseSensitivity caseSensitivity, int firstColumn,
                           int lastColumn) {
  // Existing callers keep the same API; bulk filters use matchesRow() on
  // an already prepared matcher to avoid repeated expression preparation.
  return PatternMatcher(pattern, mode, caseSensitivity)
      .matchesRow(table, row, firstColumn, lastColumn);
}

bool Util::PatternMatcher::matchesRow(const MapTableView *table, int row,
                                      int firstColumn, int lastColumn) const {
  if (!table)
    return false;

  if (Pattern.isEmpty())
    return true;

  // Preserve the original column bounds and any-matching-cell behavior.
  // Reusing the expression must not broaden a name-only filter to metadata.
  int startColumn = std::max(0, firstColumn);
  int endColumn = lastColumn;
  if (endColumn < 0 || endColumn >= table->columnCount())
    endColumn = table->columnCount() - 1;
  if (startColumn > endColumn)
    return false;

  for (int column = startColumn; column <= endColumn; ++column) {
    const auto *tableItem = table->item(row, column);
    if (!tableItem)
      continue;
    if (matches(tableItem->text()))
      return true;
  }
  return false;
}

Util::SizeUnit Util::getSizeUnit(const std::vector<uint64_t> &values) {
  uint64_t minimumNonZero = std::numeric_limits<uint64_t>::max();
  for (uint64_t value : values) {
    if (value != 0)
      minimumNonZero = std::min(minimumNonZero, value);
  }

  if (minimumNonZero == std::numeric_limits<uint64_t>::max())
    return SizeUnit::Bytes;
  if (minimumNonZero >= static_cast<uint64_t>(SizeUnit::TB))
    return SizeUnit::TB;
  if (minimumNonZero >= static_cast<uint64_t>(SizeUnit::GB))
    return SizeUnit::GB;
  if (minimumNonZero >= static_cast<uint64_t>(SizeUnit::MB))
    return SizeUnit::MB;
  if (minimumNonZero >= static_cast<uint64_t>(SizeUnit::KB))
    return SizeUnit::KB;
  return SizeUnit::Bytes;
}

QString Util::getSizeUnitName(SizeUnit unit) {
  switch (unit) {
  case SizeUnit::KB:
    return QStringLiteral("KB");
  case SizeUnit::MB:
    return QStringLiteral("MB");
  case SizeUnit::GB:
    return QStringLiteral("GB");
  case SizeUnit::TB:
    return QStringLiteral("TB");
  case SizeUnit::Bytes:
  default:
    return QStringLiteral("Bytes");
  }
}

QString Util::getSizeHeader(const QString &label, SizeUnit unit) {
  return label + QStringLiteral(" (") + getSizeUnitName(unit) +
         QStringLiteral(")");
}

QString Util::formatSize(uint64_t bytes, SizeUnit unit,
                         const MapOptions *options) {
  const uint64_t factor = static_cast<uint64_t>(unit);
  if (factor == 1 || bytes == 0)
    return formatInteger(bytes, options);
  return formatDecimal(static_cast<double>(bytes) / factor, options);
}

QString Util::formatSizeDelta(uint64_t oldBytes, uint64_t newBytes,
                              SizeUnit unit, const MapOptions *options) {
  const bool increased = newBytes >= oldBytes;
  const uint64_t magnitude =
      increased ? newBytes - oldBytes : oldBytes - newBytes;
  return (increased ? QStringLiteral("+") : QStringLiteral("-")) +
         formatSize(magnitude, unit, options);
}

QString Util::formatExactBytes(uint64_t bytes, const MapOptions *options) {
  return formatInteger(bytes, options) + QStringLiteral(" Bytes");
}

std::string Util::join(std::vector<std::string> const &strings,
                       std::string delim) {
  if (strings.empty()) {
    return std::string();
  }

  return std::accumulate(
      strings.begin() + 1, strings.end(), strings[0],
      [&delim](std::string x, std::string y) { return x + delim + y; });
}
