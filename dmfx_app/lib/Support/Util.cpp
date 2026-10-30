//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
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

bool Util::matchesPattern(const QString &baseString, const QString &pattern,
                          SearchMatchMode mode,
                          Qt::CaseSensitivity caseSensitivity) {
  if (pattern.isEmpty())
    return true;

  switch (mode) {
  case SearchMatchMode::Regex: {
    QRegularExpression::PatternOptions options =
        QRegularExpression::NoPatternOption;
    if (caseSensitivity == Qt::CaseInsensitive)
      options |= QRegularExpression::CaseInsensitiveOption;
    QRegularExpression regex(pattern, options);
    if (!regex.isValid())
      return false;
    return regex.match(baseString).hasMatch();
  }
  case SearchMatchMode::Wildcard: {
    const QRegularExpression regex = QRegularExpression::fromWildcard(
        pattern, caseSensitivity,
        QRegularExpression::DefaultWildcardConversion);
    if (!regex.isValid())
      return false;
    return regex.match(baseString).hasMatch();
  }
  case SearchMatchMode::Substring:
  default:
    return baseString.contains(pattern, caseSensitivity);
  }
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
  if (!table)
    return false;

  if (pattern.isEmpty())
    return true;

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
    if (matchesPattern(tableItem->text(), pattern, mode, caseSensitivity))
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
