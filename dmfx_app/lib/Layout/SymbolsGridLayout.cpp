#include <QWidget>
#include <dm/Config/DMFXContext.h>
#include <dm/Layout/SymbolsGridLayout.h>
#include <dm/Widgets/SymbolsTableView.h>

using namespace DMFX;

DMFX::SymbolsGridLayout::SymbolsGridLayout(const MapConfig *config,
                                           DMFX::DMFXInfo *DInfo,
                                           MapOptions *options,
                                           const DMFX::MapData *mapData)
    : QGridLayout() {
  SymbolsWidget = new QWidget();
  SymbolsWidget->setLayout(this);

  SymbolsView = new DMFX::SymbolsTableView(SymbolsWidget, config, DInfo,
                                           options, mapData);
  SymbolsView->prepareView(DMFXContext::defaultContext());
  addWidget(SymbolsView, 0, 0);
  setContentsMargins(0, 0, 0, 0);
}

DMFX::SymbolsGridLayout::~SymbolsGridLayout() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SymbolsGridLayout\n";
#endif
  delete SymbolsView;
}

DMFX::SymbolsTableView *DMFX::SymbolsGridLayout::getSymbolsTableView() const {
  return SymbolsView ? SymbolsView->getView() : nullptr;
}

QWidget *DMFX::SymbolsGridLayout::getSymbolsWidget() const {
  return SymbolsWidget;
}

bool DMFX::SymbolsGridLayout::hasSymbolsTableView() const {
  return SymbolsView && SymbolsView->hasView();
}

bool DMFX::SymbolsGridLayout::hasData() const { return hasSymbolsTableView(); }

QString DMFX::SymbolsGridLayout::dumpSymbolsForTesting() const {
  if (!SymbolsView)
    return QString();
  return SymbolsView->dumpSymbolsForTesting();
}

#include <dm/Layout/moc_SymbolsGridLayout.cpp>
