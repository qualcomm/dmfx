#ifndef DMFX_APP_TOOLS_HTMLDASHBOARD_H
#define DMFX_APP_TOOLS_HTMLDASHBOARD_H

#include <QString>

namespace DMFX {

class MapConfig;
class DMFXInfo;
class MapData;

bool emitHTMLDashboard(const MapConfig &config, DMFXInfo &info,
                       const MapData &data, const QString &inputPath,
                       QString &dashboardPath, QString &error);

} // namespace DMFX

#endif
