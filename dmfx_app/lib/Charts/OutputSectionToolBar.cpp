//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#include <QCheckBox>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPixmap>
#include <QPushButton>
#include <QSizePolicy>
#include <QToolButton>
#include <QWidget>
#include <dm/Charts/OutputSectionToolBar.h>
#include <dm/Layout/DMFXWindow.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/ScratchPad.h>

using namespace DMFX;

OutputSectionToolBar::OutputSectionToolBar(QWidget *parent, DMFXWindow *window)
    : MapToolBar(parent, window, "OutputSectionToolBar") {
  tools = this;
  OutputSectionWindow = dynamic_cast<DMFX::OutputSectionWindow *>(window);
}

OutputSectionToolBar::~OutputSectionToolBar() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying OutputSectionToolBar\n";
#endif
}

bool OutputSectionToolBar::prepareToolbar() {
  auto *logo = new QLabel(this);
  QPixmap logopix;
  if (logopix.load(":/Icons/dmfx_logo.png"))
    logo->setPixmap(logopix);
  tools->addWidget(logo);
  tools->addSeparator();

  QAction *home = tools->addAction(tr("&Home"));
  home->setObjectName("OutputSectionsHomeAction");
  connect(home, &QAction::triggered, this, [this]() {
    if (OutputSectionWindow)
      OutputSectionWindow->showSummaryView();
  });

  QAction *symbols = tools->addAction(tr("&Symbols"));
  symbols->setObjectName("OutputSectionsSymbolsAction");
  connect(symbols, &QAction::triggered, this, [this]() {
    if (OutputSectionWindow)
      OutputSectionWindow->showSymbolsView();
  });

  QAction *inputAnalysis = tools->addAction(tr("&Input Analysis"));
  inputAnalysis->setObjectName("OutputSectionsInputAnalysisAction");
  connect(inputAnalysis, &QAction::triggered, this, [this]() {
    if (OutputSectionWindow)
      OutputSectionWindow->showInputAnalysisView();
  });

  QAction *inputSections = tools->addAction(tr("&Input Sections"));
  inputSections->setObjectName("OutputSectionsInputSectionsAction");
  connect(inputSections, &QAction::triggered, this, [this]() {
    if (OutputSectionWindow)
      OutputSectionWindow->showInputSectionsView();
  });

  addScratchPadToolbarAction(this, OutputSectionWindow);

  auto *removeItem =
      tools->addAction(QIcon(":/Icons/remove_item.png"), tr("&Remove Item"));
  connect(removeItem, &QAction::triggered, Window, &DMFXWindow::showCheckBoxes,
          Qt::UniqueConnection);

  auto *updateView =
      tools->addAction(QIcon(":/Icons/update_view.png"), tr("&Update View"));
  connect(updateView, &QAction::triggered, Window, &DMFXWindow::showUpdatedView,
          Qt::UniqueConnection);

  ClearExclude = tools->addAction(QIcon(":/Icons/clear_excluded.png"),
                                  tr("&Clear Excluded IDs"));
  ClearExclude->setVisible(false);
  connect(ClearExclude, &QAction::triggered, Window,
          &DMFXWindow::clearExcludeList, Qt::UniqueConnection);

  auto *padding =
      tools->addAction(QIcon(":/Icons/show_padding.png"), tr("&Show Paddings"));
  connect(padding, &QAction::triggered, Window,
          &DMFXWindow::showPaddingTableView, Qt::UniqueConnection);

  ClearSelection = tools->addAction(QIcon(":/Icons/clear_item_selection.png"),
                                    tr("Clear S&election"));
  ClearSelection->setVisible(false);
  connect(ClearSelection, &QAction::triggered, Window,
          &DMFXWindow::clearSelection, Qt::UniqueConnection);

  HiddenColumnsMenu = new QMenu(this);
  HiddenColumnsMenu->setObjectName("HiddenColumnsMenu");
  HiddenColumnsBtn = new QToolButton(this);
  HiddenColumnsBtn->setObjectName("ColumnsToolButton");
  HiddenColumnsBtn->setText(tr("Columns"));
  HiddenColumnsBtn->setPopupMode(QToolButton::InstantPopup);
  HiddenColumnsBtn->setMenu(HiddenColumnsMenu);
  HiddenColumnsBtnAction = tools->addWidget(HiddenColumnsBtn);
  HiddenColumnsBtnAction->setVisible(false);

  auto *spacer = new QWidget();
  spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  tools->addWidget(spacer);

  auto *searchInput = new QLineEdit(tools);
  searchInput->setObjectName("OutputSectionsSearchInput");
  searchInput->setPlaceholderText(tr("Enter search text"));
  tools->addWidget(searchInput);

  auto *regexCheckBox = new QCheckBox(tr("Wildcard"), tools);
  regexCheckBox->setObjectName("OutputSectionsRegexCheckbox");
  tools->addWidget(regexCheckBox);

  auto *searchButton = new QPushButton(tr("Search"), tools);
  searchButton->setObjectName("OutputSectionsSearchButton");
  tools->addWidget(searchButton);

  auto launchSearch = [this, searchInput, regexCheckBox]() {
    if (!OutputSectionWindow || !searchInput || !regexCheckBox)
      return;
    const QString searchText = searchInput->text().trimmed();
    if (searchText.isEmpty())
      return;
    OutputSectionWindow->showSearchView(searchText, regexCheckBox->isChecked());
  };
  connect(searchButton, &QPushButton::clicked, this, launchSearch);
  connect(searchInput, &QLineEdit::returnPressed, this, launchSearch);

  auto *help = tools->addAction(QIcon(":/Icons/help.png"), tr("&Help"));
  connect(help, &QAction::triggered, Window, &DMFXWindow::showHelp,
          Qt::UniqueConnection);

  return true;
}

MapToolBar *OutputSectionToolBar::getToolbar() const { return tools; }

bool OutputSectionToolBar::hasToolbar() const { return tools != nullptr; }
