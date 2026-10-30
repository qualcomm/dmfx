// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "HTMLDashboard.h"
#include "HTMLDashboardData.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <algorithm>
#include <deque>
#include <future>
#include <memory>
#include <system_error>
#include <thread>
#include <vector>

namespace DMFX {
namespace {

using Page = HTMLDashboardData::Page;

size_t dashboardThreadCount() {
  // Allow reproducible serial comparisons without permitting unbounded workers.
  bool valid = false;
  const int requested =
      qEnvironmentVariableIntValue("DMFX_DASHBOARD_THREADS", &valid);
  const unsigned available = std::max(1u, std::thread::hardware_concurrency());
  return valid && requested > 0 ? std::min(4, requested)
                                : std::min(4u, available);
}

QString escape(const QString &text) { return text.toHtmlEscaped(); }

QString tableHTML(const HTMLDashboardData::Table &table) {
  QString html =
      "<section class=\"table-section\"" +
      QString(table.drilldown ? " data-input-drilldown=\"true\"" : "") +
      QString(table.hideWhenEmpty ? " data-hide-empty=\"true\"" : "") +
      "><h2>" + escape(table.title) + "</h2><p class=\"row-count\">" +
      QString::number(table.rows.size()) +
      " rows</p><div class=\"table-scroll\"><table><thead><tr>";
  for (const auto &header : table.headers)
    html += "<th scope=\"col\"><button type=\"button\">" + escape(header) +
            "</button></th>";
  html += "</tr></thead><tbody>";
  for (const auto &row : table.rows) {
    html += table.inputPaths
                ? "<tr data-input-paths=\"" + escape(row.inputPaths) + "\">"
                : "<tr>";
    for (const auto &cell : row.cells)
      html += "<td title=\"" + escape(cell.tooltip) + "\">" +
              escape(cell.text) + "</td>";
    html += "</tr>";
  }
  return html + "</tbody></table></div></section>";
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
  // Never fall back to truncating an existing report if temporary-file creation
  // fails.
  file->setDirectWriteFallback(false);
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

QString pageContents(const Page &page) {
  QString result;
  for (const auto &block : page.blocks) {
    result += block.before;
    if (block.table)
      result += tableHTML(*block.table);
    result += block.after;
  }
  return result;
}

QString pageHTML(const Page &page, const std::vector<Page> &pages,
                 const QString &inputPath) {
  const QString chartScript =
      page.filename == "index.html"
          ? "<script src=\"https://cdn.jsdelivr.net/npm/chart.js@4.6.1/dist/"
            "chart.umd.min.js\" "
            "integrity=\"sha384-Emf5ZVIUiarAdhkgtqK+5/Z5qIvM6QoV"
            "rS+qAVtfyZVuD5lIHrac0me485+Antp0\" crossorigin=\"anonymous\" "
            "defer></script>"
          : "";
  const QString treeScripts =
      page.filename == "input-analysis.html"
          ? "<script src=\"https://cdn.jsdelivr.net/npm/jquery@3.7.1/dist/"
            "jquery.min.js\" "
            "integrity=\"sha384-1H217gwSVyLSIfaLxHbE7dRb3v4mYCKb"
            "pQvzx0cegeju1MVsGrX5xXxAvs/HgeFs\" crossorigin=\"anonymous\" "
            "defer></script>"
            "<script src=\"https://cdn.jsdelivr.net/npm/jstree@3.3.17/dist/"
            "jstree.min.js\" "
            "integrity=\"sha384-foAvcRZ1cqpr2BrR53KQxGncZUQ2bYIq"
            "4y98ZBY0fNoWNXZW02MnL+fJ/lIyfyC+\" crossorigin=\"anonymous\" "
            "defer></script>"
          : "";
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
         "</title><link rel=\"stylesheet\" href=\"dashboard.css\">" +
         chartScript + treeScripts +
         "<script src=\"dashboard.js\" defer></script></head><body>" +
         navigation + "</nav><main><header><h1>" + escape(page.title) +
         "</h1><p>" + escape(QFileInfo(inputPath).absoluteFilePath()) +
         "</p></header><label for=\"filter\">Filter rows in this view</label>"
         "<input id=\"filter\" type=\"search\" placeholder=\"Search names, "
         "files, "
         "addresses…\">" +
         pageContents(page) + "</main></body></html>";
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
  // Fully materialize display data before any worker starts. MapData's lazy
  // caches and all widget-related presentation code remain on this thread.
  HTMLDashboardData snapshot(config, info, data);
  auto pages = snapshot.takePages();
  auto navigation = std::make_shared<std::vector<Page>>();
  for (const auto &page : pages)
    navigation->push_back({page.filename, page.title, {}});
  const std::shared_ptr<const std::vector<Page>> destinations = navigation;
  std::vector<size_t> order;
  for (size_t index = 1; index < pages.size(); ++index)
    order.push_back(index);
  order.push_back(0);

  PendingFiles pendingFiles;
  if (!stageAsset(directory, "dashboard.css", pendingFiles, error) ||
      !stageAsset(directory, "dashboard.js", pendingFiles, error))
    return false;

  // Bound both concurrent work and completed HTML buffers. Keeping every page
  // future alive would retain large rendered documents until export finishes.
  struct Job {
    size_t index;
    std::future<QByteArray> rendered;
  };
  std::deque<Job> jobs;
  size_t next = 0;
  const auto concurrency = dashboardThreadCount();
  try {
    while (next < order.size() || !jobs.empty()) {
      while (next < order.size() && jobs.size() < concurrency) {
        const auto index = order[next++];
        const QString filename = pages[index].filename;
        auto render = [page = std::move(pages[index]), destinations,
                       inputPath]() {
          return pageHTML(page, *destinations, inputPath).toUtf8();
        };
        std::future<QByteArray> rendered;
        if (concurrency == 1) {
          rendered = std::async(std::launch::deferred, std::move(render));
        } else {
          try {
            rendered = std::async(std::launch::async, render);
          } catch (const std::system_error &) {
            // Thread-resource exhaustion must not prevent a valid serial
            // export.
            rendered = std::async(std::launch::deferred, std::move(render));
          }
        }
        jobs.push_back({index, std::move(rendered)});
        pages[index].filename = filename;
      }
      auto job = std::move(jobs.front());
      jobs.pop_front();
      const auto contents = job.rendered.get();
      if (!stageFile(directory, pages[job.index].filename, contents,
                     pendingFiles, error))
        return false;
    }
  } catch (const std::exception &exception) {
    error = "Unable to render dashboard: " +
            QString::fromLocal8Bit(exception.what());
    return false;
  }

  // No final file changes before every asset/page has staged successfully.
  // Preserve deterministic commit order and publish the homepage last.
  for (auto &file : pendingFiles) {
    if (!file->commit()) {
      error =
          "Unable to write " + file->fileName() + ": " + file->errorString();
      return false;
    }
  }
  for (const auto &name : {"chart.umd.min.js", "jquery.min.js", "jstree.min.js",
                           "third-party-licenses.txt"}) {
    QFile file(directory.filePath(name));
    const QFileInfo assetInfo(file);
    if ((assetInfo.exists() || assetInfo.isSymLink()) && !file.remove()) {
      error = "Unable to remove obsolete dashboard asset " + file.fileName() +
              ": " + file.errorString();
      return false;
    }
  }
  dashboardPath = directory.absolutePath();
  return true;
}

} // namespace DMFX
