//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_WIDGETS_MAPTABLEWIDGETITEM_H
#define DM_WIDGETS_MAPTABLEWIDGETITEM_H

#include <QTableWidgetItem>

namespace DMFX {
// Base table cell item class.
class MapTableWidgetItem : public QTableWidgetItem {

public:
  MapTableWidgetItem(const QString &text);
  MapTableWidgetItem(const QString &text, const uint64_t id);
  virtual ~MapTableWidgetItem();
  const uint64_t getTableDataID() { return TableDataID; }

protected:
  const uint64_t TableDataID;
};

} // Namespace DMFX

#endif // DM_WIDGETS_MAPTABLEWIDGETITEM_H
