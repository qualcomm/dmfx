// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include <QApplication>
#include <QElapsedTimer>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/InputAnalysisWindow.h>
#include <dm/Layout/InputSectionWindow.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/RulesWindow.h>
#include <dm/Layout/SearchWindow.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Layout/SymbolsWindow.h>
#include <dm/Widgets/MapTableWidgetItem.h>
#include <dm/Widgets/MatchedInputSectionsTableView.h>
#include <dm/Widgets/OutputSectionTableView.h>
#include <dm/Widgets/RuleSymbolsTableView.h>
#include <dm/Widgets/RulesTableView.h>
#include <dm/Widgets/SymbolsTableView.h>

#include <algorithm>
#include <iostream>
#include <memory>

int main(int argc, char **argv) {
  QApplication application(argc, argv);
  if (argc != 2 && argc != 3)
    return 1;
  DMFX::MapConfig config;
  config.setMapFileName(argv[1]);
  if (argc == 3)
    config.setELFFileName(argv[2]);
  DMFX::DMFXInfo info;
  DMFX::MapData data(&config);
  QElapsedTimer timer;
  // Report timings without pass/fail thresholds tied to a particular machine.
  // All widget preparation and filtering runs on the QApplication thread.
  auto measure = [&](const char *name, auto operation) {
    timer.restart();
    operation();
    std::cout << name << "=" << timer.nsecsElapsed() / 1000000.0 << " ms\n";
  };
  int loaded = 1;
  measure("load", [&]() { loaded = data.readBinaryMap(); });
  if (loaded != 0)
    return 1;
  {
    std::unique_ptr<DMFX::SummaryWindow> summary;
    std::unique_ptr<DMFX::OutputSectionWindow> outputs;
    std::unique_ptr<DMFX::SymbolsWindow> symbols;
    std::unique_ptr<DMFX::InputSectionWindow> inputs;
    std::unique_ptr<DMFX::RulesWindow> rules;
    std::unique_ptr<DMFX::InputAnalysisWindow> analysis;
    std::unique_ptr<DMFX::SearchWindow> search;
    measure("summary", [&]() {
      summary = std::make_unique<DMFX::SummaryWindow>(
          &config, &info, &data, std::vector<DMFX::DMFXAppPlugin *>{});
    });
    measure("outputs", [&]() {
      outputs =
          std::make_unique<DMFX::OutputSectionWindow>(&config, &info, &data);
    });
    measure("symbols", [&]() {
      symbols = std::make_unique<DMFX::SymbolsWindow>(&config, &info, &data);
    });
    DMFX::MapDataTypes::OutputSectionIDType selectedOutput = 0;
    const auto &outputRecords = data.getOutputSectionVector();
    for (size_t index = 0; index < outputRecords.size(); ++index)
      if (outputRecords[index] &&
          data.getOutputSectionName(*outputRecords[index]) == ".text")
        selectedOutput = index;
    auto *outputTable = outputs->findChild<DMFX::OutputSectionTableView *>(
        QStringLiteral("OutputSectionTableView"));
    if (outputTable) {
      for (int row = 0; row < outputTable->rowCount(); ++row) {
        auto *entry =
            dynamic_cast<DMFX::MapTableWidgetItem *>(outputTable->item(row, 0));
        if (entry && entry->getTableDataID() == selectedOutput) {
          measure("output_symbol_click_first", [&]() {
            outputTable->handleOutputSectionCellClick(row, 0);
            application.processEvents();
          });
          break;
        }
      }
    }
    symbols->show();
    application.processEvents();
    measure("output_symbol_filter_first", [&]() {
      symbols->showSymbolsForOutputSection(selectedOutput);
      application.processEvents();
    });
    measure("output_symbol_filter_same_20", [&]() {
      for (int iteration = 0; iteration < 20; ++iteration)
        symbols->showSymbolsForOutputSection(selectedOutput);
      application.processEvents();
    });
    measure("output_symbol_filter_switch_20", [&]() {
      for (int iteration = 0; iteration < 20; ++iteration)
        symbols->showSymbolsForOutputSection(iteration % 2 ? selectedOutput
                                                           : 0);
      application.processEvents();
    });
    std::unique_ptr<DMFX::SymbolsWindow> scopedSymbols;
    measure("output_symbol_scoped_prepare", [&]() {
      scopedSymbols = std::make_unique<DMFX::SymbolsWindow>(
          &config, &info, &data, nullptr, selectedOutput);
    });
    std::cout << "all_symbol_rows="
              << symbols->getSymbolsTableView()->rowCount()
              << " scoped_symbol_rows="
              << scopedSymbols->getSymbolsTableView()->rowCount() << '\n';
    measure("output_symbol_scoped_display", [&]() {
      scopedSymbols->showSymbolsForOutputSection(selectedOutput);
      application.processEvents();
    });
    std::unique_ptr<DMFX::SymbolsWindow> unscopedSymbols;
    measure("output_symbol_unscoped_first", [&]() {
      unscopedSymbols =
          std::make_unique<DMFX::SymbolsWindow>(&config, &info, &data);
      unscopedSymbols->showWindow();
      unscopedSymbols->getSymbolsTableView()->showSymbolsForOutputSection(
          selectedOutput);
      application.processEvents();
    });
    measure("output_symbol_scoped_same_20", [&]() {
      for (int iteration = 0; iteration < 20; ++iteration)
        scopedSymbols->showSymbolsForOutputSection(selectedOutput);
      application.processEvents();
    });
    measure("inputs", [&]() {
      inputs =
          std::make_unique<DMFX::InputSectionWindow>(&config, &info, &data);
    });
    measure("rules", [&]() {
      rules = std::make_unique<DMFX::RulesWindow>(&config, &info, &data);
    });
    measure("analysis", [&]() {
      analysis =
          std::make_unique<DMFX::InputAnalysisWindow>(&config, &info, &data);
      analysis->showWindow();
    });
    measure("search_prepare", [&]() {
      search = std::make_unique<DMFX::SearchWindow>(&config, &info, &data);
    });
    measure("search_20", [&]() {
      for (int iteration = 0; iteration < 20; ++iteration)
        search->applySearch(iteration % 2 ? "*text*" : "*data*", true);
    });
    measure("rule_filter_20", [&]() {
      for (int iteration = 0; iteration < 20; ++iteration)
        rules->getRulesTableViewForTesting()->filterRules(
            iteration % 2 ? "*text*" : "*data*");
    });
    measure("rule_drilldown_200", [&]() {
      const auto &records = data.getRuleVector();
      for (size_t index = 0; index < std::min<size_t>(200, records.size());
           ++index)
        rules->getMatchedInputSectionsTableViewForTesting()
            ->showInputSectionsForRule(records[index].rule_id);
    });
    measure("symbol_drilldown_200", [&]() {
      const auto &records = data.getInputSectionVector();
      for (size_t index = 0; index < std::min<size_t>(200, records.size());
           ++index)
        rules->getRuleSymbolsTableViewForTesting()->showSymbolsForInputSection(
            index);
    });
  }
  DMFX::DMFXContext::deleteDefaultContext();
  std::cout << "GUI performance probe passed\n";
  return 0;
}
