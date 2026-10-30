//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Charts/DMFXStatusBar.h>
#include <dm/Plugin/DMFXAppPlugin.h>

#include <QMainWindow>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QWidget>

using namespace DMFX;

// Minimal plain-Qt plugin used by dmfx-app-plugin-api-probe to exercise
// DMFXAppPlugin's generic view-manipulation helpers against a real plugin
// view (not just a hand-built widget tree). Deliberately avoids
// CustomViewGenerator, matching the "Minimal Plugin Example" documented in
// dmfx_app/docs/app-plugins.md.
class MyApiTestPlugin : public DMFXAppPlugin {
public:
  MyApiTestPlugin() : DMFXAppPlugin("My Api Test Plugin") {}

  QWidget *CreateView(const MapConfig *config,
                      QWidget *parent = nullptr) override {
    auto *window = new QMainWindow(parent);
    window->setWindowTitle(GetTitle());
    DMFXStatusBar::enable(window, config);

    auto *central = new QWidget(window);
    auto *layout = new QVBoxLayout(central);

    auto *table = new QTableWidget(2, 2, central);
    table->setObjectName("ApiTestTable");
    table->setHorizontalHeaderLabels({"Feature", "State"});
    table->setItem(0, 0, new QTableWidgetItem("feature_a"));
    table->setItem(0, 1, new QTableWidgetItem("enabled"));
    table->setItem(1, 0, new QTableWidgetItem("feature_b"));
    table->setItem(1, 1, new QTableWidgetItem("disabled"));
    layout->addWidget(table);

    window->setCentralWidget(central);
    return window;
  }
};

DMFX_DECLARE_APP_PLUGIN(MyApiTestPlugin)
