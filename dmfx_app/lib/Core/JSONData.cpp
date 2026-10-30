//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QFile>
#include <dm/Config/MapConfig.h>
#include <dm/Core/JSONData.h>
#include <dm/Support/MsgHandler.h>

using namespace DMFX;

JSONData::JSONData(const std::string JSONFile) : QObject() {
  // Load data
  std::pair<bool, QString> JSONLoadStatus;
  JSONLoadStatus = loadJSON(JSONFile);
  isLoaded = JSONLoadStatus.first;
  // Process JSON
  processJSON(JSONLoadStatus.second);
}

JSONData::~JSONData() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying JSONData"
            << "\n";
#endif
}

std::pair<bool, QString> JSONData::loadJSON(const std::string JSONFile) {
  QFile file;
  // TODO: Get file name input from cmd.
  file.setFileName(QString::fromStdString(JSONFile));
  bool status = file.open(QIODevice::ReadOnly | QIODevice::Text);
  QString fileContents = file.readAll();
  file.close();
#ifdef DEBUG_DMFX
  if (!status)
    ASSERT(0, "Error Opening JSON File.");
#endif
  return std::make_pair(status, fileContents);
}

void JSONData::processJSON(const QString fileContents) {
  JSONDocument = QJsonDocument::fromJson(fileContents.toUtf8());
  if (!isNull() || isEmpty())
    DocumentObject = JSONDocument.object();
}

const QJsonObject &JSONData::getDocumentObject() const {
  return DocumentObject;
}

#include <dm/Core/moc_JSONData.cpp>
