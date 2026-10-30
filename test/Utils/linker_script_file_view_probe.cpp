#include <QAction>
#include <QApplication>
#include <QByteArray>
#include <QCheckBox>
#include <QDockWidget>
#include <QFileInfo>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QToolBar>
#include <QTreeWidget>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/LinkerScriptFileWindow.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/SummaryWindow.h>

#include <algorithm>
#include <iostream>
#include <string>

namespace {
int Failures = 0;

void expectTrue(bool condition, const std::string &what) {
  if (condition)
    return;
  std::cerr << "FAIL: " << what << "\n";
  ++Failures;
}

void expectEqual(const QString &actual, const QString &expected,
                 const std::string &what) {
  if (actual == expected)
    return;
  std::cerr << "FAIL: " << what << " expected " << expected.toStdString()
            << " got " << actual.toStdString() << "\n";
  ++Failures;
}

QAction *findAction(QToolBar &toolBar, const QString &objectName) {
  for (QAction *action : toolBar.actions()) {
    if (action && action->objectName() == objectName)
      return action;
  }
  return nullptr;
}

QToolBar *findSummaryToolbar(QWidget &window) {
  for (QToolBar *toolBar : window.findChildren<QToolBar *>()) {
    if (toolBar && toolBar->windowTitle() == QStringLiteral("SummaryToolBar"))
      return toolBar;
  }
  return nullptr;
}

QToolBar *findOutputSectionToolbar(QWidget &window) {
  for (QToolBar *toolBar : window.findChildren<QToolBar *>()) {
    if (toolBar &&
        toolBar->windowTitle() == QStringLiteral("OutputSectionToolBar"))
      return toolBar;
  }
  return nullptr;
}

QToolBar *findLinkerScriptToolbar(QWidget &window) {
  return window.findChild<QToolBar *>(
      QStringLiteral("LinkerScriptFileToolBar"));
}

bool treeContainsFile(const QString &tree, const QString &fileName) {
  const QStringList lines = tree.split(QLatin1Char('\n'));
  for (const QString &line : lines) {
    if (line.trimmed() == fileName)
      return true;
  }
  return false;
}

} // namespace

int main(int argc, char **argv) {
  if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
  QApplication app(argc, argv);

  if (argc != 2) {
    std::cerr << "usage: " << argv[0] << " <map-file>\n";
    return 2;
  }

  DMFX::MapConfig config;
  config.setMapFileName(argv[1]);
  DMFX::MapData mapData(&config);
  expectTrue(mapData.readBinaryMap() == 0, "readBinaryMap");

  DMFX::DMFXInfo dInfo;
  DMFX::SummaryWindow summaryWindow(&config, &dInfo, &mapData, {}, nullptr);
  expectTrue(summaryWindow.validateWindow(), "validate summary window");

  QToolBar *summaryToolbar = findSummaryToolbar(summaryWindow);
  expectTrue(summaryToolbar != nullptr, "find summary toolbar");
  QAction *linkerScriptAction =
      summaryToolbar ? findAction(*summaryToolbar,
                                  QStringLiteral("LinkerScriptFileAction"))
                     : nullptr;
  expectTrue(linkerScriptAction != nullptr,
             "find linker script action on summary toolbar");

  QAction *outputSectionsAction =
      summaryToolbar
          ? findAction(*summaryToolbar, QStringLiteral("OutputSectionsAction"))
          : nullptr;
  if (outputSectionsAction)
    outputSectionsAction->trigger();
  auto *outputSectionWindow = summaryWindow.getOutputSectionWindowForTesting();
  expectTrue(outputSectionWindow != nullptr, "launch output sections view");
  if (outputSectionWindow) {
    QToolBar *outputToolbar = findOutputSectionToolbar(*outputSectionWindow);
    expectTrue(outputToolbar != nullptr, "find output sections toolbar");
    if (outputToolbar)
      expectTrue(findAction(*outputToolbar,
                            QStringLiteral("LinkerScriptFileAction")) ==
                     nullptr,
                 "linker script action removed from output sections toolbar");
  }

  if (linkerScriptAction)
    linkerScriptAction->trigger();

  DMFX::LinkerScriptFileWindow *window =
      summaryWindow.getLinkerScriptFileWindowForTesting();
  expectTrue(window != nullptr, "launch Linker Script File window");
  if (!window) {
    DMFX::DMFXContext::deleteDefaultContext();
    return 1;
  }

  expectTrue(window->validateWindow(), "validate Linker Script File window");
  expectTrue(
      window->windowTitle().endsWith(QStringLiteral("Linker Script File")),
      "Linker Script File window title");
  expectTrue(window->contentsViewIsReadOnlyForTesting(),
             "linker script contents editor is read-only");
  expectTrue(
      window->centralWidget()->styleSheet().contains(QStringLiteral("#232629")),
      "linker script view uses dark stylesheet");
  expectTrue(window->findChild<QTextEdit *>(
                 QStringLiteral("LinkerScriptFileContents")) != nullptr,
             "find linker script contents editor");

  QToolBar *linkerScriptToolbar = findLinkerScriptToolbar(*window);
  expectTrue(linkerScriptToolbar != nullptr, "find linker script toolbar");
  QAction *scratchPadAction =
      linkerScriptToolbar
          ? findAction(*linkerScriptToolbar, QStringLiteral("ScratchPadAction"))
          : nullptr;
  expectTrue(scratchPadAction != nullptr,
             "find Scratchpad action on linker script toolbar");
  if (scratchPadAction) {
    scratchPadAction->trigger();
    app.processEvents();
  }
  auto *scratchPadDock =
      window->findChild<QDockWidget *>(QStringLiteral("ScratchPadDockWidget"));
  expectTrue(scratchPadDock != nullptr, "find linker script Scratchpad dock");
  expectTrue(scratchPadDock && scratchPadDock->isVisible(),
             "show linker script Scratchpad dock");

  auto *searchInput =
      window->findChild<QLineEdit *>(QStringLiteral("LinkerScriptSearchInput"));
  auto *regexCheckbox = window->findChild<QCheckBox *>(
      QStringLiteral("LinkerScriptRegexCheckbox"));
  auto *searchButton = window->findChild<QPushButton *>(
      QStringLiteral("LinkerScriptSearchButton"));
  auto *resetButton = window->findChild<QPushButton *>(
      QStringLiteral("LinkerScriptResetButton"));
  auto *contentsView = window->findChild<QTextEdit *>(
      QStringLiteral("LinkerScriptFileContents"));
  expectTrue(searchInput != nullptr, "find linker script search input");
  expectTrue(regexCheckbox != nullptr, "find linker script Wildcard checkbox");
  expectTrue(regexCheckbox &&
                 regexCheckbox->text() == QStringLiteral("Wildcard"),
             "linker script Wildcard checkbox label");
  expectTrue(searchButton != nullptr, "find linker script Search button");
  expectTrue(resetButton != nullptr, "find linker script Reset button");

  const QString tree = window->dumpTreeForTesting();
  expectTrue(!tree.isEmpty(), "linker script tree is populated");
  expectTrue(tree.contains(QStringLiteral("script.t")),
             "tree contains root linker script");
  expectEqual(
      tree.trimmed(),
      QStringLiteral(
          "script.t\n  a.t\n    b.t\n      c.t\n      d.t\n    e.t\n  f.t"),
      "include hierarchy");
  for (const auto &file : mapData.getLinkerScriptFileVector()) {
    expectTrue(
        treeContainsFile(
            tree, QFileInfo(QString::fromStdString(file.file_path)).fileName()),
        "tree contains " + QFileInfo(QString::fromStdString(file.file_path))
                               .fileName()
                               .toStdString());
  }

  const auto &files = mapData.getLinkerScriptFileVector();
  expectTrue(files.size() >= 2, "map contains included linker scripts");
  const auto rootFile =
      std::find_if(files.begin(), files.end(), [](const auto &file) {
        return QFileInfo(QString::fromStdString(file.file_path)).fileName() ==
               QStringLiteral("script.t");
      });
  if (rootFile != files.end()) {
    const QString filePath = QString::fromStdString(rootFile->file_path);
    expectTrue(window->clickTreePathForTesting(filePath),
               "click root linker script path");
    expectEqual(window->displayedContentsForTesting(),
                QString::fromStdString(rootFile->file_contents),
                "root linker script contents");

    if (searchInput && regexCheckbox && searchButton && resetButton &&
        contentsView) {
      regexCheckbox->setChecked(false);
      searchInput->setText(QStringLiteral("include"));
      searchButton->click();
      expectTrue(contentsView->extraSelections().size() == 2,
                 "plain linker script search highlights all matches");

      regexCheckbox->setChecked(true);
      searchInput->setText(QStringLiteral("*align*"));
      searchButton->click();
      expectTrue(contentsView->extraSelections().isEmpty(),
                 "glob regex search is case-sensitive");

      searchInput->setText(QStringLiteral("*ALIGN*"));
      searchButton->click();
      expectTrue(contentsView->extraSelections().size() == 1,
                 "glob regex search finds ALIGN within linker script line");
      expectTrue(contentsView->extraSelections()
                     .constFirst()
                     .cursor.selectedText()
                     .contains(QStringLiteral("ALIGN")),
                 "glob regex search highlights the ALIGN match");

      searchInput->setText(QStringLiteral("*INCLUDE*"));
      searchButton->click();
      expectTrue(contentsView->extraSelections().size() == 2,
                 "glob regex search highlights all matching lines");

      resetButton->click();
      expectTrue(contentsView->extraSelections().isEmpty(),
                 "Reset clears linker script search highlights");
      expectEqual(searchInput->text(), QStringLiteral("*INCLUDE*"),
                  "Reset preserves linker script search text");

      regexCheckbox->setChecked(false);
      searchInput->clear();
      searchButton->click();
      expectTrue(contentsView->extraSelections().isEmpty(),
                 "empty search clears linker script highlights");
    }
  }

  for (const auto &file : files) {
    const QString filePath = QString::fromStdString(file.file_path);
    expectTrue(window->clickTreePathForTesting(filePath),
               "click linker script file path");
    expectEqual(window->displayedContentsForTesting(),
                QString::fromStdString(file.file_contents),
                "display contents for " +
                    QFileInfo(filePath).fileName().toStdString());
  }

  DMFX::DMFXContext::deleteDefaultContext();
  if (Failures != 0)
    return 1;

  std::cout << "Linker script tree and file contents verified\n";
  std::cout << "Linker Script File view probe passed\n";
  return 0;
}
