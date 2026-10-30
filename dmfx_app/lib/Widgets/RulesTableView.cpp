//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#include <QFile>
#include <QHeaderView>
#include <QVBoxLayout>
#include <dm/Core/MapData.h>
#include <dm/Support/Util.h>
#include <dm/Widgets/MapTableView.h>
#include <dm/Widgets/MapTableWidgetItem.h>
#include <dm/Widgets/RulesTableView.h>

using namespace DMFX;

namespace {

QString formatRuleText(const QString &storedRuleText) {
  const int ruleMetadataIndex =
      storedRuleText.indexOf(QStringLiteral(" #Rule "));
  if (ruleMetadataIndex < 0)
    return storedRuleText;

  QString ruleText = storedRuleText.left(ruleMetadataIndex).trimmed();
  if (ruleText.endsWith(QLatin1Char(',')))
    ruleText.chop(1);
  return ruleText.trimmed();
}

QString formatRuleToolTip(const QString &storedRuleText) {
  const QString ruleText = formatRuleText(storedRuleText);
  const int ruleMetadataIndex =
      storedRuleText.indexOf(QStringLiteral(" #Rule "));
  if (ruleMetadataIndex < 0)
    return ruleText + QStringLiteral(", Origin:Unavailable");

  const int originStart =
      storedRuleText.indexOf(QLatin1Char(','), ruleMetadataIndex);
  const QString ruleNumber =
      (originStart < 0 ? storedRuleText.mid(ruleMetadataIndex)
                       : storedRuleText.mid(ruleMetadataIndex,
                                            originStart - ruleMetadataIndex))
          .trimmed();

  if (originStart < 0)
    return ruleText + QStringLiteral(", ") + ruleNumber +
           QStringLiteral(", Origin:Unavailable");

  const int originEnd =
      storedRuleText.indexOf(QLatin1Char(','), originStart + 1);
  const QString origin =
      (originEnd < 0
           ? storedRuleText.mid(originStart + 1)
           : storedRuleText.mid(originStart + 1, originEnd - originStart - 1))
          .trimmed();
  const QString originText = origin.isEmpty()
                                 ? QStringLiteral("Origin:Unavailable")
                                 : QStringLiteral("Origin:") + origin;
  return ruleText + QStringLiteral(", ") + ruleNumber + QStringLiteral(", ") +
         originText;
}

} // namespace

DMFX::RulesTableView::RulesTableView(QWidget *parent, const MapConfig *,
                                     DMFX::DMFXInfo *, MapOptions *,
                                     const DMFX::MapData *mapData)
    : QWidget(parent), MapData(mapData) {}

bool DMFX::RulesTableView::prepareView(DMFXContext &) {
  setObjectName("RulesTableView");

  QFile styleFile(":/StyleSheets/tableview_dark.qss");
  if (styleFile.open(QFile::ReadOnly))
    setStyleSheet(QString::fromLatin1(styleFile.readAll().trimmed()));

  if (!Table) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    Table = new MapTableView(this);
    Table->setObjectName("RulesTable");
    Table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    Table->setSelectionBehavior(QAbstractItemView::SelectRows);
    Table->setSelectionMode(QAbstractItemView::SingleSelection);
    if (Table->horizontalHeader())
      Table->horizontalHeader()->setDefaultAlignment(Qt::AlignCenter |
                                                     Qt::AlignVCenter);
    layout->addWidget(Table);
    setLayout(layout);

    connect(Table, &QTableWidget::cellClicked, this,
            &DMFX::RulesTableView::handleRuleCellClick, Qt::UniqueConnection);
  }

  QStringList headers;
  headers << QString::fromStdString("Output Section")
          << QString::fromStdString("Rule");
  Table->setColumnCount(headers.size());
  Table->setHorizontalHeaderLabels(headers);

  if (!MapData) {
    IsPrepared = true;
    return false;
  }

  const auto &outputSections = MapData->getOutputSectionVector();
  const auto &rules = MapData->getRuleVector();

  Table->setSortingEnabled(false);
  Table->clearContents();
  int rowCount = 0;
  for (const auto &rule : rules) {
    if (rule.rule_id != 0)
      ++rowCount;
  }
  Table->setRowCount(rowCount);

  int row = 0;
  auto addRuleRow = [&](const DMFX::MapData::Rule &rule,
                        const QString &sectionName) {
    auto *sectionItem = new MapTableWidgetItem(sectionName, rule.rule_id);
    sectionItem->setToolTip(sectionName);
    Table->setItem(row, 0, sectionItem);

    const QString storedRuleText =
        QString::fromStdString(MapData->getStringFromId(rule.rule_string_id));
    const QString ruleText = formatRuleText(storedRuleText);
    auto *ruleItem = new MapTableWidgetItem(ruleText, rule.rule_id);
    ruleItem->setToolTip(formatRuleToolTip(storedRuleText));
    Table->setItem(row, 1, ruleItem);
    ++row;
  };

  for (size_t sectionIndex = 0; sectionIndex < outputSections.size();
       ++sectionIndex) {
    const auto *section = outputSections[sectionIndex];
    const QString sectionName =
        section ? QString::fromStdString(
                      MapData->getStringFromId(section->output_section_name_id))
                : QString();
    if (sectionName.isEmpty())
      continue;

    for (const auto &rule : rules) {
      if (rule.rule_id == 0)
        continue;
      if (rule.output_section_id != sectionIndex)
        continue;
      addRuleRow(rule, sectionName);
    }
  }

  for (const auto &rule : rules) {
    if (rule.rule_id == 0)
      continue;

    const QString sectionName =
        rule.output_section_id < outputSections.size() &&
                outputSections[rule.output_section_id]
            ? QString::fromStdString(MapData->getStringFromId(
                  outputSections[rule.output_section_id]
                      ->output_section_name_id))
            : QString();
    if (!sectionName.isEmpty())
      continue;
    addRuleRow(rule, QString());
  }

  Table->setSortingEnabled(true);

  IsPrepared = true;
  return rowCount != 0;
}

bool DMFX::RulesTableView::filterRules(const QString &pattern) {
  if (!Table)
    return false;
  resetRulesFilter();
  if (pattern.isEmpty())
    return false;

  bool match = false;
  for (int row = 0; row < Table->rowCount(); ++row) {
    const bool rowMatches = Util::tableRowMatches(
        Table, row, pattern, Util::SearchMatchMode::Wildcard, Qt::CaseSensitive,
        /*firstColumn=*/1, /*lastColumn=*/1);
    Table->setRowHidden(row, !rowMatches);
    match = match || rowMatches;
  }
  return match;
}

void DMFX::RulesTableView::resetRulesFilter() {
  if (!Table)
    return;
  for (int row = 0; row < Table->rowCount(); ++row)
    Table->showRow(row);
}

void DMFX::RulesTableView::handleRuleCellClick(int row, int) {
  if (!Table)
    return;

  auto *item = dynamic_cast<MapTableWidgetItem *>(Table->item(row, 0));
  if (!item)
    return;

  emit ruleSelected(
      static_cast<MapDataTypes::RuleIDType>(item->getTableDataID()));
}

#include <dm/Widgets/moc_RulesTableView.cpp>
