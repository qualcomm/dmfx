//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_MAPTABLEVIEW_H
#define DM_WIDGETS_MAPTABLEVIEW_H

#include <QMap>
#include <QTableWidget>
#include <dm/Config/DMFXContext.h>
#include <unordered_map>
#include <unordered_set>

class QWidget;

namespace DMFX {

class DMFXContext;
class MapTableWidgetItem;
// View class for all tables
class MapTableView : public QTableWidget {
  Q_OBJECT

public:
  MapTableView(QWidget *parent, int rows = 0, int columns = 0);
  virtual bool prepareView(DMFXContext &);
  virtual QTableWidget *getView() const;
  virtual bool verifyView() const;
  virtual ~MapTableView();
  virtual bool hasView() const;
  virtual void configure();
  void setSortingEnabled(bool enable);
  void setUniformRowHeights(bool enable);
  bool hasUniformRowHeights() const { return UniformRowHeights; }
  bool addCheckBoxToTableRows();
  void clearExcludeList();
  // Hide All Rows
  void hideAllRows();
  bool restoreTableRows();
  std::unordered_set<uint64_t> &getExcludeTableDataIDs() {
    return ExcludeTableDataIDs;
  }
  bool getIsBeingEdited() const;

  void setHorizontalHeaderLabelsAndToolTip(const QStringList &header,
                                           const QStringList &headerToolTip);
  void hideColumnByLogicalIndex(int logicalIndex);
  void restoreColumn(int logicalIndex);
  const QMap<int, QString> &getHiddenColumns() const { return HiddenColumns; }

protected:
  void sortBySizeColumn();
  void sortByColumn(int logicalIndex);

  std::unordered_set<uint64_t> ExcludeTableDataIDs;
  // Denotes edit state of the widget, this is set when performing
  // operations like row removal and unset after completion
  bool IsBeingEdited = false;
  QMap<int, QString> HiddenColumns;
  int LastSortedColumn = -1;
  Qt::SortOrder LastSortOrder = Qt::AscendingOrder;
  bool UniformRowHeights = false;

Q_SIGNALS:
  void setWaitState();
  void setIdleState();
  void hiddenColumnsChanged();

public Q_SLOTS:
  virtual bool refreshView(std::string type);
  void setIsBeingEdited(bool state);
};

} // Namespace DMFX

#endif // DM_WIDGETS_MAPTABLEVIEW_H
