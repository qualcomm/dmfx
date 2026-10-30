// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include <dm/Core/MapData.h>
#include <dm/Widgets/RulesTableData.h>

namespace DMFX {

RulesTableData::RulesTableData(const MapData &data) {
  const auto &outputs = data.getOutputSectionVector();
  const auto &rules = data.getRuleVector();
  std::vector<std::vector<const MapData::Rule *>> grouped(outputs.size());
  // Group once, retaining the GUI's output-section order and unnamed-rule tail.
  std::vector<const MapData::Rule *> unnamed;
  for (const auto &rule : rules) {
    if (rule.rule_id == 0)
      continue;
    const auto *output = data.getOutputSectionFromID(rule.output_section_id);
    if (output && !data.getOutputSectionName(*output).empty())
      grouped[rule.output_section_id].push_back(&rule);
    else
      unnamed.push_back(&rule);
  }
  auto append = [&](const MapData::Rule &rule, const QString &name) {
    const QString stored =
        QString::fromStdString(data.getStringFromId(rule.rule_string_id));
    const int metadata = stored.indexOf(QStringLiteral(" #Rule "));
    QString text = metadata < 0 ? stored : stored.left(metadata).trimmed();
    if (metadata >= 0 && text.endsWith(QLatin1Char(',')))
      text.chop(1);
    if (metadata >= 0)
      text = text.trimmed();
    QString origin;
    const int start =
        metadata < 0 ? -1 : stored.indexOf(QLatin1Char(','), metadata);
    if (start >= 0) {
      const int end = stored.indexOf(QLatin1Char(','), start + 1);
      origin = (end < 0 ? stored.mid(start + 1)
                        : stored.mid(start + 1, end - start - 1))
                   .trimmed();
    }
    if ((name.trimmed().isEmpty() && text.trimmed().isEmpty()) ||
        origin.startsWith(QStringLiteral("Internal-LinkerScript")))
      return;
    const QString tooltip =
        text + ", Origin:" + (origin.isEmpty() ? "Unavailable" : origin);
    Rows.push_back({rule.rule_id, name, text, tooltip,
                    data.getInputSectionIDsForRule(rule.rule_id).size()});
  };
  for (size_t index = 0; index < outputs.size(); ++index)
    for (const auto *rule : grouped[index])
      append(*rule, QString::fromStdString(
                        data.getOutputSectionName(*outputs[index])));
  for (const auto *rule : unnamed)
    append(*rule, QString());
}

const std::vector<RulesTableData::Row> &RulesTableData::getRows() const {
  return Rows;
}

} // namespace DMFX
