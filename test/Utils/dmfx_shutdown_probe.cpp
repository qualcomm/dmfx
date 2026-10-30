// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QAbstractButton>
#include <QApplication>
#include <QFile>
#include <QMessageBox>
#include <QPointer>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <algorithm>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/SummaryWindow.h>
#include <iostream>
#include <string>
#include <vector>

int dmfxApplicationMain(int argc, char **argv);

namespace {

bool openSecondaryView = false;
bool expectFailure = false;
bool deleteOnClose = false;
bool explicitQuit = false;
bool expectNoEventLoop = false;
bool repeatLaunch = false;
bool quitSignalSeen = false;
bool deliveringQuitSignal = false;
bool destroyedDuringQuit = false;
bool timedOut = false;
QPointer<QApplication> application;
QPointer<QWidget> mainWindow;
QPointer<QWidget> secondaryWindow;

void acceptExitConfirmation() {
  if (auto *dialog =
          qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
    dialog->button(QMessageBox::Yes)->click();
    return;
  }
  QTimer::singleShot(10, application, acceptExitConfirmation);
}

void closeApplicationWindows() {
  if (QThread::currentThread()->loopLevel() > 0) {
    for (QWidget *window : QApplication::topLevelWidgets()) {
      auto *summary = qobject_cast<DMFX::SummaryWindow *>(window);
      if (!window->isVisible() || window->parentWidget() ||
          qobject_cast<QMessageBox *>(window))
        continue;
      QObject::connect(application, &QApplication::aboutToQuit,
                       []() { deliveringQuitSignal = false; });
      mainWindow = window;
      if (deleteOnClose)
        window->setAttribute(Qt::WA_DeleteOnClose);
      if (explicitQuit) {
        QApplication::quit();
        return;
      }
      if (openSecondaryView) {
        if (!summary) {
          timedOut = true;
          QApplication::quit();
          return;
        }
        secondaryWindow = summary->showOutputSectionsView();
        QTimer::singleShot(0, application, acceptExitConfirmation);
        summary->quitDMFX();
      } else {
        window->close();
      }
      return;
    }
  }
  QTimer::singleShot(10, application, closeApplicationWindows);
}

void scheduleShutdown() {
  application = qobject_cast<QApplication *>(QCoreApplication::instance());
  QObject::connect(application, &QObject::destroyed,
                   []() { destroyedDuringQuit = deliveringQuitSignal; });
  QObject::connect(application, &QApplication::aboutToQuit, []() {
    quitSignalSeen = true;
    deliveringQuitSignal = true;
  });
  QTimer::singleShot(10000, application, []() {
    timedOut = true;
    QApplication::quit();
  });
  QTimer::singleShot(0, application, closeApplicationWindows);
}

Q_COREAPP_STARTUP_FUNCTION(scheduleShutdown)

} // namespace

TEST(ApplicationShutdown, DestroysWindowsAndApplicationAfterLaunch) {
  if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", "offscreen");
  const int argc = DMFXTest::argumentCount();
  char **argv = DMFXTest::arguments();
  std::vector<std::string> arguments = {argv[0]};
  for (int index = 1; index < argc; ++index) {
    if (std::string(argv[index]) == "--open-secondary-view")
      openSecondaryView = true;
    else if (std::string(argv[index]) == "--expect-failure")
      expectFailure = true;
    else if (std::string(argv[index]) == "--delete-on-close")
      deleteOnClose = true;
    else if (std::string(argv[index]) == "--explicit-quit")
      explicitQuit = true;
    else if (std::string(argv[index]) == "--expect-no-event-loop")
      expectNoEventLoop = true;
    else if (std::string(argv[index]) == "--repeat")
      repeatLaunch = true;
    else
      arguments.emplace_back(argv[index]);
  }

  QTemporaryDir temporaryDirectory;
  if (!temporaryDirectory.isValid())
    FAIL() << "Cannot continue this scenario";
  const char *inputOptions[] = {"--map-file", "--text-map",   "--gnu-map",
                                "--archive",  "--elf",        "--diff",
                                "--elf-diff", "--plugin-view"};
  const bool hasInput =
      std::any_of(std::begin(inputOptions), std::end(inputOptions),
                  [&](const char *option) {
                    return std::find(arguments.begin(), arguments.end(),
                                     option) != arguments.end();
                  });
  if (!hasInput && !expectFailure) {
    const QString mapPath = temporaryDirectory.filePath("shutdown.map.txt");
    QFile mapFile(mapPath);
    if (!mapFile.open(QIODevice::WriteOnly))
      FAIL() << "Cannot continue this scenario";
    mapFile.write(
        "# Linker from Test Version 1.0\n"
        "# Linker based on LLVM version: 1.0\n"
        "# Output Section and Layout \n"
        ".text\t0x1000\t0x10 # Offset: 0x20, LMA: 0x1000, Alignment: 0x4, "
        "Flags: SHF_ALLOC|SHF_EXECINSTR, Type: SHT_PROGBITS\n"
        ".text.part\t0x1000\t0x10\tlibsample.a(member.o)\t"
        "#SHT_PROGBITS,SHF_ALLOC|SHF_EXECINSTR,16\n"
        "\t0x1000\t\tfunction_one\n");
    mapFile.close();
    arguments.emplace_back("--text-map");
    arguments.push_back(mapPath.toStdString());
  }

  std::vector<char *> applicationArguments;
  for (std::string &argument : arguments)
    applicationArguments.push_back(argument.data());
  applicationArguments.push_back(nullptr);

  const int launchCount = repeatLaunch ? 3 : 1;
  for (int launch = 0; launch < launchCount; ++launch) {
    quitSignalSeen = false;
    deliveringQuitSignal = false;
    destroyedDuringQuit = false;
    timedOut = false;
    const int result = dmfxApplicationMain(static_cast<int>(arguments.size()),
                                           applicationArguments.data());
    const bool expectedSignal = !expectFailure && !expectNoEventLoop;
    SCOPED_TRACE(launch);
    EXPECT_EQ(expectFailure ? 1 : 0, result);
    EXPECT_EQ(expectedSignal, quitSignalSeen);
    EXPECT_FALSE(destroyedDuringQuit);
    EXPECT_FALSE(timedOut);
    EXPECT_TRUE(application.isNull());
    EXPECT_TRUE(mainWindow.isNull());
    EXPECT_TRUE(secondaryWindow.isNull());
    EXPECT_EQ(nullptr, QCoreApplication::instance());
    ASSERT_FALSE(HasFailure());
  }
  std::cout << "Application shutdown probe passed\n";
}
