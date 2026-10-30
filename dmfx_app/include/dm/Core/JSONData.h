//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_CORE_JSONDATA_H
#define DM_CORE_JSONDATA_H

#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <string>

class QJsonObject;

namespace DMFX {

class MapConfig;
class DMFXInfo;
class JSONData : public QObject {
  Q_OBJECT
public:
  JSONData(const std::string JSONFile);
  ~JSONData();

  std::pair<bool, QString> loadJSON(const std::string file);

  void processJSON(const QString fileContents);

  const bool isEmpty() const { return JSONDocument.isEmpty(); }

  const bool isNull() const { return JSONDocument.isNull(); }

  const bool isFileLoaded() const { return isLoaded; }

  const QJsonDocument &getJSONDocument() const { return JSONDocument; }

  const QJsonObject &getDocumentObject() const;

private:
  bool isLoaded = false;
  QJsonDocument JSONDocument;
  QJsonObject DocumentObject;
};

} // Namespace DMFX

#endif // DM_CORE_JSONDATA_H
