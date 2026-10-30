#include "HTMLDashboard.h"
#include <QChartView>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QPieSeries>
#include <QSaveFile>
#include <QTabWidget>
#include <QTableWidget>
#include <QTreeWidget>
#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/InputAnalysisWindow.h>
#include <dm/Layout/InputSectionWindow.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/RulesWindow.h>
#include <dm/Layout/SegmentsWindow.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Layout/SymbolsWindow.h>
#include <dm/Widgets/MatchedInputSectionsTableView.h>
#include <dm/Widgets/RuleSymbolsTableView.h>
#include <dm/Widgets/RulesTableView.h>
#include <memory>
#include <vector>

namespace DMFX {
namespace {

struct Page {
  QString filename;
  QString title;
  QString contents;
};

QString escape(const QString &text) { return text.toHtmlEscaped(); }

QString tableHTML(const QTableWidget &table, const QString &title) {
  QString html = "<section class=\"table-section\"><h2>" + escape(title) +
                 "</h2><p class=\"row-count\">" +
                 QString::number(table.rowCount()) +
                 " rows</p><div class=\"table-scroll\"><table><thead><tr>";
  QList<int> columns;
  for (int column = 0; column < table.columnCount(); ++column) {
    const auto *header = table.horizontalHeaderItem(column);
    if (!header || header->text().isEmpty())
      continue;
    columns.append(column);
    html += "<th scope=\"col\"><button type=\"button\">" +
            escape(header->text()) + "</button></th>";
  }
  html += "</tr></thead><tbody>";
  for (int row = 0; row < table.rowCount(); ++row) {
    html += "<tr>";
    for (int column : columns) {
      const auto *item = table.item(row, column);
      html += "<td title=\"" + escape(item ? item->toolTip() : QString()) +
              "\">" + escape(item ? item->text() : QString()) + "</td>";
    }
    html += "</tr>";
  }
  return html + "</tbody></table></div></section>";
}

QString treeHTML(const QTreeWidgetItem &item) {
  QString html = "<li>" + escape(item.text(0));
  if (item.childCount()) {
    html += "<ul>";
    for (int childIndex = 0; childIndex < item.childCount(); ++childIndex)
      html += treeHTML(*item.child(childIndex));
    html += "</ul>";
  }
  return html + "</li>";
}

QString widgetHTML(QWidget &widget, const QString &title,
                   bool includeCharts = true) {
  const auto tabs = widget.findChildren<QTabWidget *>();
  for (auto *tab : tabs) {
    const int originalIndex = tab->currentIndex();
    for (int tabIndex = 0; tabIndex < tab->count(); ++tabIndex)
      tab->setCurrentIndex(tabIndex);
    tab->setCurrentIndex(originalIndex);
  }
  QString html;
  const auto chartViews = includeCharts ? widget.findChildren<QChartView *>()
                                        : QList<QChartView *>();
  for (auto *chartView : chartViews) {
    for (auto *series : chartView->chart()->series()) {
      auto *pie = qobject_cast<QPieSeries *>(series);
      if (!pie)
        continue;
      html += "<section><h2>Section Summary</h2><div class=\"table-scroll\">"
              "<table><thead><tr><th>Section Type</th><th>Size (Bytes)</th>"
              "</tr></thead><tbody>";
      for (auto *slice : pie->slices())
        html += "<tr><td>" + escape(slice->label()) + "</td><td>" +
                QString::number(slice->value(), 'f', 0) + "</td></tr>";
      html += "</tbody></table></div></section>";
    }
  }
  for (auto *tree : widget.findChildren<QTreeWidget *>()) {
    html += "<section><h2>All Inputs</h2><ul class=\"input-tree\">";
    for (int row = 0; row < tree->topLevelItemCount(); ++row)
      html += treeHTML(*tree->topLevelItem(row));
    html += "</ul></section>";
  }
  for (auto *table : widget.findChildren<QTableWidget *>()) {
    QString tableTitle = title;
    bool isTabTable = false;
    for (auto *tab : tabs) {
      const int tabIndex = tab->indexOf(table);
      if (tabIndex >= 0) {
        isTabTable = true;
        tableTitle = tab->tabText(tabIndex).remove('&');
      }
    }
    if (!tabs.isEmpty() && !isTabTable)
      continue;
    if (table->columnCount())
      html += tableHTML(*table, tableTitle);
  }
  if (html.isEmpty())
    html = "<p>No records available for this input.</p>";
  return html;
}

QString linkerScriptsHTML(const MapData &data) {
  QString html;
  for (const auto &file : data.getLinkerScriptFileVector()) {
    if (file.file_path.empty())
      continue;
    html += "<details><summary>" +
            escape(QString::fromStdString(file.file_path)) + "</summary>";
    if (file.is_found)
      html += "<pre>" + escape(QString::fromStdString(file.file_contents)) +
              "</pre>";
    else
      html += "<p>Linker script contents unavailable.</p>";
    html += "</details>";
  }
  return html.isEmpty() ? "<p>No linker script records available.</p>" : html;
}

QString summaryHTML(const MapData &data) {
  const auto totals = data.getOutputSectionSizeTotalsByType();
  uint64_t totalSize = 0;
  for (const auto &entry : totals)
    totalSize += entry.second;
  const QStringList colors = {"#64b5f6", "#81c784", "#ffb74d", "#ba68c8",
                              "#ef9a9a", "#90a4ae", "#4dd0e1"};
  QStringList stops;
  QString legend =
      "<table><thead><tr><th>Section Type</th><th>Size (Bytes)</th>"
      "<th>Share</th></tr></thead><tbody>";
  double angle = 0;
  int colorIndex = 0;
  for (const auto &entry : totals) {
    const QString color = colors[colorIndex++ % colors.size()];
    const double share = totalSize ? 100.0 * entry.second / totalSize : 0;
    const double nextAngle = angle + 3.6 * share;
    stops.append(color + " " + QString::number(angle, 'f', 4) + "deg " +
                 QString::number(nextAngle, 'f', 4) + "deg");
    angle = nextAngle;
    legend +=
        "<tr><td><span class=\"swatch\" style=\"background:" + color +
        "\"></span>" +
        escape(QString::fromStdString(data.getSectionTypeString(entry.first))) +
        "</td><td>" + QString::number(entry.second) + "</td><td>" +
        QString::number(share, 'f', 2) + "%</td></tr>";
  }
  const QString background =
      totalSize ? "conic-gradient(" + stops.join(',') + ")" : "#334155";
  return "<section><h2>Size Summary</h2><p>Total: " +
         QString::number(totalSize) +
         " Bytes</p><div class=\"size-summary\"><div class=\"donut\" "
         "role=\"img\" aria-label=\"Section size breakdown\" "
         "style=\"background:" +
         background + "\"></div><div class=\"table-scroll\">" + legend +
         "</tbody></table></div></div></section>";
}

QString rulesHTML(RulesWindow &window) {
  auto *rulesView = window.findChild<RulesTableView *>();
  auto *inputsView = window.findChild<MatchedInputSectionsTableView *>();
  auto *symbolsView = window.findChild<RuleSymbolsTableView *>();
  if (!rulesView || !inputsView || !symbolsView)
    return "<p>No rule records available for this input.</p>";
  auto *rules = rulesView->findChild<QTableWidget *>();
  auto *inputs = inputsView->findChild<QTableWidget *>();
  auto *symbols = symbolsView->findChild<QTableWidget *>();
  if (!rules || !inputs || !symbols)
    return "<p>No rule records available for this input.</p>";
  QString html = tableHTML(*rules, "Rules");
  html += "<h2>Rule Drilldown</h2><p>Expand a rule to see its matched input "
          "sections and their symbols.</p>";
  for (int ruleRow = 0; ruleRow < rules->rowCount(); ++ruleRow) {
    rulesView->handleRuleCellClick(ruleRow, 0);
    html += "<details><summary>" + escape(rules->item(ruleRow, 0)->text()) +
            " — " + escape(rules->item(ruleRow, 1)->text()) + "</summary>" +
            tableHTML(*inputs, "Matched Input Sections");
    for (int inputRow = 0; inputRow < inputs->rowCount(); ++inputRow) {
      inputsView->handleInputSectionCellClick(inputRow, 0);
      html += "<details><summary>" + escape(inputs->item(inputRow, 0)->text()) +
              " — " + escape(inputs->item(inputRow, 1)->text()) + "</summary>" +
              tableHTML(*symbols, "Symbols") + "</details>";
    }
    html += "</details>";
  }
  return html;
}

using PendingFiles = std::vector<std::unique_ptr<QSaveFile>>;

bool stageFile(const QDir &directory, const QString &name,
               const QByteArray &contents, PendingFiles &pendingFiles,
               QString &error) {
  const QString destination = directory.filePath(name);
  if (QFileInfo(destination).isSymLink()) {
    error =
        "Unable to write " + destination + ": symbolic links are not supported";
    return false;
  }
  auto file = std::make_unique<QSaveFile>(destination);
  if (!file->open(QIODevice::WriteOnly) ||
      file->write(contents) != contents.size()) {
    error = "Unable to write " + destination + ": " + file->errorString();
    return false;
  }
  pendingFiles.push_back(std::move(file));
  return true;
}

bool stageAsset(const QDir &directory, const QString &name,
                PendingFiles &pendingFiles, QString &error) {
  QFile resource(":/HTMLDashboard/" + name);
  if (!resource.open(QIODevice::ReadOnly)) {
    error = "Unable to read dashboard resource " + name + ": " +
            resource.errorString();
    return false;
  }
  const QByteArray contents = resource.readAll();
  if (resource.error() != QFileDevice::NoError) {
    error = "Unable to read dashboard resource " + name + ": " +
            resource.errorString();
    return false;
  }
  return stageFile(directory, name, contents, pendingFiles, error);
}

QString pageHTML(const Page &page, const std::vector<Page> &pages,
                 const QString &inputPath) {
  QString navigation = "<nav aria-label=\"Views\"><h2>DMFX Dashboard</h2>";
  for (const auto &destination : pages)
    navigation +=
        "<a href=\"" + escape(destination.filename) + "\"" +
        (destination.filename == page.filename ? " aria-current=\"page\""
                                               : "") +
        ">" + escape(destination.title) + "</a>";
  return "<!doctype html><html lang=\"en\"><head><meta charset=\"utf-8\">"
         "<meta name=\"viewport\" "
         "content=\"width=device-width,initial-scale=1\">"
         "<title>" +
         escape(page.title + " — " + QFileInfo(inputPath).fileName()) +
         "</title><link rel=\"stylesheet\" href=\"dashboard.css\">"
         "<script src=\"dashboard.js\" defer></script></head><body>" +
         navigation + "</nav><main><header><h1>" + escape(page.title) +
         "</h1><p>" + escape(QFileInfo(inputPath).absoluteFilePath()) +
         "</p></header><label for=\"filter\">Filter rows in this view</label>"
         "<input id=\"filter\" type=\"search\" placeholder=\"Search names, "
         "files, "
         "addresses…\">" +
         page.contents + "</main></body></html>";
}

} // namespace

bool emitHTMLDashboard(const MapConfig &config, DMFXInfo &info,
                       const MapData &data, const QString &inputPath,
                       QString &dashboardPath, QString &error) {
  dashboardPath.clear();
  error.clear();
  const QString inputName = QFileInfo(inputPath).fileName();
  QDir directory(QDir::current().filePath("dmfx_" + inputName + "_dashboard"));
  if (QFileInfo(directory.absolutePath()).isSymLink()) {
    error = "Unable to create dashboard directory: symbolic links are not "
            "supported: " +
            directory.absolutePath();
    return false;
  }
  if (!QDir().mkpath(directory.absolutePath())) {
    error = "Unable to create dashboard directory: " + directory.absolutePath();
    return false;
  }
  std::vector<Page> pages;
  {
    SummaryWindow window(&config, &info, &data);
    pages.push_back(
        {"index.html", "Summary",
         summaryHTML(data) + widgetHTML(window, "Map Information", false)});
  }
  QString searchContents;
  {
    OutputSectionWindow window(&config, &info, &data);
    QString contents = widgetHTML(window, "Output Sections");
    pages.push_back({"output-sections.html", "Output Sections", contents});
    searchContents += contents;
  }
  {
    RulesWindow window(&config, &info, &data);
    pages.push_back({"rules.html", "Rules", rulesHTML(window)});
  }
  {
    InputSectionWindow window(&config, &info, &data);
    QString contents = widgetHTML(window, "Input Sections");
    pages.push_back({"input-sections.html", "Input Sections", contents});
    searchContents += contents;
  }
  {
    SymbolsWindow window(&config, &info, &data);
    QString contents = widgetHTML(window, "Symbols");
    pages.push_back({"symbols.html", "Symbols", contents});
    searchContents += contents;
  }
  {
    SegmentsWindow window(&config, &info, &data);
    QString contents = widgetHTML(window, "Segments");
    pages.push_back({"segments.html", "Segments", contents});
    searchContents += contents;
  }
  {
    InputAnalysisWindow window(&config, &info, &data);
    pages.push_back({"input-analysis.html", "Input Analysis",
                     widgetHTML(window, "All Inputs")});
  }
  pages.push_back({"search.html", "Search", searchContents});
  pages.push_back(
      {"linker-scripts.html", "Linker Scripts", linkerScriptsHTML(data)});
  PendingFiles pendingFiles;
  if (!stageAsset(directory, "dashboard.css", pendingFiles, error) ||
      !stageAsset(directory, "dashboard.js", pendingFiles, error))
    return false;
  for (const auto &page : pages) {
    if (page.filename == "index.html")
      continue;
    if (!stageFile(directory, page.filename,
                   pageHTML(page, pages, inputPath).toUtf8(), pendingFiles,
                   error))
      return false;
  }
  if (!stageFile(directory, pages.front().filename,
                 pageHTML(pages.front(), pages, inputPath).toUtf8(),
                 pendingFiles, error))
    return false;
  for (auto &file : pendingFiles) {
    if (!file->commit()) {
      error =
          "Unable to write " + file->fileName() + ": " + file->errorString();
      return false;
    }
  }
  dashboardPath = directory.absolutePath();
  return true;
}

} // namespace DMFX
