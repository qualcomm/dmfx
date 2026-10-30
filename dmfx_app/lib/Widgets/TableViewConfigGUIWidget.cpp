//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <dm/Config/MapConfig.h>
#include <dm/Support/MsgHandler.h>
#include <dm/Widgets/TableViewConfigGUIWidget.h>

using namespace DMFX;

TableViewConfigGUIWidget::TableViewConfigGUIWidget(const MapConfig *config,
                                                   DMFXInfo *DInfo,
                                                   MapOptions *options,
                                                   const MapData *mapData,
                                                   QWidget *parent)
    : QWidget(parent) {
  Q_UNUSED(config);
  Q_UNUSED(DInfo);
  Q_UNUSED(options);
  Q_UNUSED(mapData);
  mainLayout = new QGridLayout();
  setLayout(mainLayout);
}

void TableViewConfigGUIWidget::prepareWidget(
    const std::unordered_map<MapTableView *, QString> &tableViewsMap) {
  for (auto item : tableViewsMap) {
    MapTableView *table = item.first;
    // If the table is empty or processed for columns then continue
    if (!table || processedTableView.find(table) != processedTableView.end() ||
        !(table->columnCount()))
      continue;
    QHBoxLayout *tableCols = new QHBoxLayout();
    QLabel *label = new QLabel();
    // Set the label from the received map for table
    label->setText(item.second);
    tableCols->addWidget(label);
    // For each column in table add a check box
    for (int idx = 0; idx < table->columnCount(); idx++) {
      auto columnItem = table->horizontalHeaderItem(idx);
      QCheckBox *columnCheckBox = new QCheckBox(columnItem->text());
      columnCheckBox->setProperty("checkboxStyleClass", "searchCheckbox");
      // Update checkbox state as per column visibility
      columnCheckBox->setCheckState(Qt::Checked);
      if (table->isColumnHidden(idx))
        columnCheckBox->setCheckState(Qt::Unchecked);
      checkBoxToColumnMap.insert({columnCheckBox, std::make_pair(table, idx)});
      tableCols->addWidget(columnCheckBox);
      // connect checkbox state change to column hidding/unhidding operation
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
      connect(columnCheckBox, &QCheckBox::checkStateChanged, this,
              &TableViewConfigGUIWidget::handleCheckBoxToggle,
              Qt::UniqueConnection);
#else
      connect(columnCheckBox, &QCheckBox::stateChanged, this,
              &TableViewConfigGUIWidget::handleCheckBoxToggle,
              Qt::UniqueConnection);
#endif
    }
    processedTableView[table] = true;
    mainLayout->addLayout(tableCols, processedTableView.size(), 0);
  }
}

void TableViewConfigGUIWidget::handleCheckBoxToggle(int state) {
  QCheckBox *obj = dynamic_cast<QCheckBox *>(sender());
  if (checkBoxToColumnMap.find(obj) == checkBoxToColumnMap.end())
    ASSERT(0, "Table/Column not found\n");
  // If current state is unchecked hide the column else show it
  if (state == Qt::Unchecked)
    checkBoxToColumnMap[obj].first->hideColumn(checkBoxToColumnMap[obj].second);
  else
    checkBoxToColumnMap[obj].first->showColumn(checkBoxToColumnMap[obj].second);
}

TableViewConfigGUIWidget::~TableViewConfigGUIWidget() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying TableViewConfigGUIWidget"
            << "\n";
#endif
}

#include <dm/Widgets/moc_TableViewConfigGUIWidget.cpp>
