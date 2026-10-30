//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#include <dm/Charts/MapPieSeries.h>
#include <dm/Config/MapConfig.h>

using namespace DMFX;

MapPieSeries::MapPieSeries(QObject *parent) : QPieSeries(parent) {}

MapPieSeries::~MapPieSeries() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying MapPieSeries\n";
#endif
}

#include <dm/Charts/moc_MapPieSeries.cpp>