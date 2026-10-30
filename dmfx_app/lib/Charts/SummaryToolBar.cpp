//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QCheckBox>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QPushButton>
#include <QSizePolicy>
#include <QWidget>
#include <dm/Charts/SummaryToolBar.h>
#include <dm/Layout/ScratchPad.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Layout/ViewHelp.h>
#include <dm/Plugin/DMFXAppPlugin.h>

using namespace DMFX;

SummaryToolBar::SummaryToolBar(DMFX::SummaryWindow *window, QWidget *parent)
    : QToolBar("SummaryToolBar", parent), Window(window) {
  setIconSize(QSize(32, 32));
}

void SummaryToolBar::prepareToolbar(
    QAction *toggleInfoAction,
    const std::vector<DMFXAppPlugin *> &customPlugins) {
  auto *logo = new QLabel(this);
  QPixmap logopix;
  if (logopix.load(":/Icons/dmfx_logo.png"))
    logo->setPixmap(logopix);
  addWidget(logo);

  addSeparator();

  // Optional Info Table visibility toggle.
  if (toggleInfoAction)
    addAction(toggleInfoAction);

  const bool hasOutputSections = Window && Window->hasOutputSections();
  if (hasOutputSections) {
    auto *outputSections = addAction(tr("&Output Sections"));
    outputSections->setObjectName("OutputSectionsAction");
    connect(outputSections, &QAction::triggered, Window,
            &DMFX::SummaryWindow::showOutputSectionsView, Qt::UniqueConnection);

    auto *rules = addAction(tr("&Rules"));
    rules->setObjectName("RulesAction");
    connect(rules, &QAction::triggered, Window,
            &DMFX::SummaryWindow::showRulesView, Qt::UniqueConnection);
  }
  auto *inputSections = addAction(tr("&Input Sections"));
  inputSections->setObjectName("InputSectionsAction");
  connect(inputSections, &QAction::triggered, Window,
          &DMFX::SummaryWindow::showInputSectionsView, Qt::UniqueConnection);

  auto *symbols = addAction(tr("&Symbols"));
  symbols->setObjectName("SymbolsAction");
  connect(symbols, &QAction::triggered, Window,
          &DMFX::SummaryWindow::showSymbolsView, Qt::UniqueConnection);

  auto *inputAnalysis = addAction(tr("&Input Analysis"));
  inputAnalysis->setObjectName("InputAnalysisAction");
  connect(inputAnalysis, &QAction::triggered, Window,
          &DMFX::SummaryWindow::showInputAnalysisView, Qt::UniqueConnection);

  auto *segments = addAction(tr("&Segments"));
  segments->setObjectName("SegmentsAction");
  connect(segments, &QAction::triggered, Window,
          &DMFX::SummaryWindow::showSegmentsView, Qt::UniqueConnection);

  auto *linkerScriptFiles = addAction(
      QIcon(":/Icons/linker_script_hierarchy.png"), tr("&Open Linker Scripts"));
  linkerScriptFiles->setObjectName("LinkerScriptFileAction");
  connect(linkerScriptFiles, &QAction::triggered, Window,
          &DMFX::SummaryWindow::showLinkerScriptFileView, Qt::UniqueConnection);

  addScratchPadToolbarAction(this, Window);

  for (DMFXAppPlugin *plugin : customPlugins) {
    if (!plugin)
      continue;
    QAction *pluginAction = addAction(plugin->GetTitle());
    connect(pluginAction, &QAction::triggered, this,
            [this, plugin]() { Window->showPluginView(plugin); });
  }

  // Spacer to push quit/help to the right
  auto *spacer = new QWidget();
  spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  addWidget(spacer);

  SearchInput = new QLineEdit(this);
  SearchInput->setObjectName("SummarySearchInput");
  SearchInput->setPlaceholderText(tr("Enter search text"));
  addWidget(SearchInput);

  RegexCheckbox = new QCheckBox(tr("Wildcard"), this);
  RegexCheckbox->setObjectName("SummaryRegexCheckbox");
  addWidget(RegexCheckbox);

  SearchButton = new QPushButton(tr("Search"), this);
  SearchButton->setObjectName("SummarySearchButton");
  addWidget(SearchButton);

  auto launchSearch = [this]() {
    if (!Window || !SearchInput)
      return;
    const QString searchText = SearchInput->text().trimmed();
    if (searchText.isEmpty())
      return;
    const bool useRegex = RegexCheckbox && RegexCheckbox->isChecked();
    Window->showSearchView(searchText, useRegex);
  };
  connect(SearchButton, &QPushButton::clicked, this, launchSearch);
  connect(SearchInput, &QLineEdit::returnPressed, this, launchSearch);

  addViewHelpAction(this, Window, ViewHelpKind::Summary);

  auto *quit = addAction(QIcon(":/Icons/quit.png"), tr("&Quit"));
  quit->setObjectName("SummaryQuitAction");
  connect(quit, &QAction::triggered, Window, &DMFX::SummaryWindow::quitDMFX,
          Qt::QueuedConnection);
}

SummaryToolBar::~SummaryToolBar() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SummaryToolBar\n";
#endif
}
