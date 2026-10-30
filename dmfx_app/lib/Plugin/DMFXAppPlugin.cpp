//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Plugin/DMFXAppPlugin.h>

#include <QMainWindow>
#include <QStatusBar>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QWidget>
#include <dm/Charts/DMFXStatusBar.h>

using namespace DMFX;

namespace {
QMainWindow *findOwningWindow(QWidget *view) {
  if (!view)
    return nullptr;
  return qobject_cast<QMainWindow *>(view->window());
}

DMFXStatusBar *findStatusBar(QStatusBar *statusBar) {
  if (!statusBar || !statusBar->inherits("DMFX::DMFXStatusBar"))
    return nullptr;
  return static_cast<DMFXStatusBar *>(statusBar);
}
} // namespace

DMFXAppPlugin::DMFXAppPlugin(const QString &name) : PluginName(name) {}

DMFXAppPlugin::~DMFXAppPlugin() = default;

QString DMFXAppPlugin::GetViewTitle(const QWidget *view) {
  return view ? view->windowTitle() : QString();
}

void DMFXAppPlugin::SetViewTitle(QWidget *view, const QString &title) {
  if (view)
    view->setWindowTitle(title);
}

void DMFXAppPlugin::ShowStatusMessage(QWidget *view, const QString &message,
                                      StatusMessageSeverity severity) {
  QMainWindow *window = findOwningWindow(view);
  if (!window)
    return;

  if (auto *statusBar = findStatusBar(window->statusBar()))
    statusBar->setStatusMessage(message, severity);
  else
    window->statusBar()->showMessage(message);
}

void DMFXAppPlugin::ClearStatusMessage(QWidget *view) {
  QMainWindow *window = findOwningWindow(view);
  if (!window)
    return;

  if (auto *statusBar = findStatusBar(window->statusBar()))
    statusBar->clearStatusMessage();
  else
    window->statusBar()->clearMessage();
}

QTableWidget *DMFXAppPlugin::FindTable(QWidget *view,
                                       const QString &tableName) {
  if (!view)
    return nullptr;

  if (!tableName.isEmpty())
    return view->findChild<QTableWidget *>(tableName);

  const QList<QTableWidget *> tables = view->findChildren<QTableWidget *>();
  return tables.isEmpty() ? nullptr : tables.first();
}

int DMFXAppPlugin::AddTableRow(QWidget *view, const QStringList &values,
                               const QString &tableName, int row) {
  QTableWidget *table = FindTable(view, tableName);
  if (!table)
    return -1;

  const int insertAt =
      (row < 0 || row > table->rowCount()) ? table->rowCount() : row;
  table->insertRow(insertAt);
  for (int column = 0; column < values.size() && column < table->columnCount();
       ++column)
    table->setItem(insertAt, column, new QTableWidgetItem(values[column]));
  return insertAt;
}

bool DMFXAppPlugin::RemoveTableRow(QWidget *view, int row,
                                   const QString &tableName) {
  QTableWidget *table = FindTable(view, tableName);
  if (!table || row < 0 || row >= table->rowCount())
    return false;

  table->removeRow(row);
  return true;
}

bool DMFXAppPlugin::SetTableCellText(QWidget *view, int row, int column,
                                     const QString &text,
                                     const QString &tableName) {
  QTableWidget *table = FindTable(view, tableName);
  if (!table || row < 0 || row >= table->rowCount() || column < 0 ||
      column >= table->columnCount())
    return false;

  QTableWidgetItem *item = table->item(row, column);
  if (!item) {
    item = new QTableWidgetItem();
    table->setItem(row, column, item);
  }
  item->setText(text);
  return true;
}

QString DMFXAppPlugin::GetTableCellText(QWidget *view, int row, int column,
                                        const QString &tableName) {
  QTableWidget *table = FindTable(view, tableName);
  if (!table || row < 0 || row >= table->rowCount() || column < 0 ||
      column >= table->columnCount())
    return QString();

  QTableWidgetItem *item = table->item(row, column);
  return item ? item->text() : QString();
}
