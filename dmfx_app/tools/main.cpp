//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include "CommandLineDriver.h"
#include "HTMLDashboard.h"

#include <QApplication>
#include <QDateTime>
#include <QFile>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QMainWindow>
#include <QPointer>
#include <QScreen>
#include <QtGlobal>
#include <cstdlib>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/DiffWindow.h>
#include <dm/Layout/ELFDiffWindow.h>
#include <dm/Layout/InputAnalysisWindow.h>
#include <dm/Layout/OpenMapFileDialog.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Plugin/DMFXAppPluginLoader.h>
#include <dm/Support/Logger.h>
#include <dm/Support/Timer.h>
#include <dm/Support/Util.h>
#include <filesystem>
#include <iostream>
#include <memory>
#include <optional>
#include <system_error>
#include <vector>

using namespace DMFX;

DMTimer *T = nullptr;
std::unique_ptr<MapConfig> config = nullptr;
std::unique_ptr<DMFXInfo> DInfo = nullptr;
std::unique_ptr<DMFXAppPluginLoader> pluginLoader = nullptr;

namespace {

struct ApplicationState {
  std::unique_ptr<QApplication> application;
  QtMessageHandler previousMessageHandler;

  ~ApplicationState() {
    pluginLoader.reset();
    DInfo.reset();
    config.reset();
    DMFXContext::deleteDefaultContext();
    T = nullptr;
    application.reset();
    qInstallMessageHandler(previousMessageHandler);
  }
};

struct WindowState {
  QPointer<QWidget> window;

  ~WindowState() { delete window.data(); }
};

struct InputFileArgument {
  const char *option;
  std::string path;
};

std::optional<InputFileArgument>
getPrimaryInputArgument(const MapConfig &config) {
  if (config.hasELFFile() &&
      (!config.hasMapFile() ||
       config.getMapFileName() == config.getELFFileName())) {
    return InputFileArgument{"--elf", config.getELFFileName()};
  }
  if (config.hasArchiveFile())
    return InputFileArgument{"--archive", config.getArchiveFileName()};
  if (config.hasMapFile())
    return InputFileArgument{"--map-file", config.getMapFileName()};
  if (config.hasELFFile())
    return InputFileArgument{"--elf", config.getELFFileName()};
  return std::nullopt;
}

void logInputFileError(
    const std::optional<InputFileArgument> &input = std::nullopt) {
  Logger *logger = DInfo ? DInfo->getLogger() : nullptr;
  if (!logger)
    return;

  if (!input) {
    logger->CriticalDiagnostic("InputFileUnavailable",
                               "Input file unavailable.");
    return;
  }

  std::error_code error;
  if (!std::filesystem::exists(input->path, error) && !error) {
    logger->CriticalDiagnostic(
        "InputFileNotFound", "Input file was not found.",
        {{"option", input->option}, {"path", input->path}});
    return;
  }

  std::vector<Logger::DiagnosticField> fields = {{"option", input->option},
                                                 {"path", input->path}};
  if (error)
    fields.push_back({"filesystem_error", error.message()});
  logger->CriticalDiagnostic("InputFileInvalid",
                             "Input file is invalid or unreadable.", fields);
}

void logCriticalDiagnostic(
    const std::string &code, const std::string &message,
    const std::vector<Logger::DiagnosticField> &fields = {}) {
  if (DInfo && DInfo->getLogger())
    DInfo->getLogger()->CriticalDiagnostic(code, message, fields);
}

void printPluginLoadDiagnostics(const DMFXAppPluginLoader *loader,
                                const QString &pluginPath) {
  bool printedAny = false;
  if (loader) {
    for (const QString &error : loader->errors()) {
      std::cerr << error.toStdString() << "\n";
      printedAny = true;
    }
  }

  if (!printedAny) {
    std::cerr << "No DMFX app plugins found in: " << pluginPath.toStdString()
              << "\n";
  }
}

} // namespace

// Message handler.
// prints the log messages.
void messageHandler(QtMsgType type, const QMessageLogContext &context,
                    const QString &msg);

// Shell Status code.
#define SUCCESS 0
#define FAILURE 1

int main(int argc, char **argv) {
  // Log handler.
  ApplicationState applicationState{nullptr,
                                    qInstallMessageHandler(messageHandler)};

  // Main Window
  for (int argumentIndex = 1; argumentIndex < argc; ++argumentIndex) {
    if (QString::fromLocal8Bit(argv[argumentIndex]) == "--dashboard" ||
        QString::fromLocal8Bit(argv[argumentIndex]) == "-dashboard") {
      qputenv("QT_QPA_PLATFORM", "offscreen");
      break;
    }
  }
  applicationState.application = std::make_unique<QApplication>(argc, argv);
  QApplication *a = applicationState.application.get();

  // Configure.
  config = std::make_unique<MapConfig>();
  DInfo = std::make_unique<DMFXInfo>();

  // Create base timer.
  if (config->showTimingStats()) {
    T = new DMTimer(DMFXContext::defaultContext(), "DMFX Timer",
                    "DMFX base application timer");
    T->start();
    DInfo->recordTimer(T, /*parent timer*/ nullptr);
  }

  CommandLine::Driver driver(*a);
  const std::optional<CommandLine::CommandLineOptions> commandLineOptions =
      driver.parseCommandLineOptions();
  if (!commandLineOptions)
    return FAILURE;
  const CommandLine::CommandLineOptions &options = *commandLineOptions;

  std::unique_ptr<MapConfig> oldConfig = nullptr;
  std::unique_ptr<MapConfig> newConfig = nullptr;
  std::unique_ptr<MapData> mapData = nullptr;
  std::unique_ptr<MapData> oldMapData = nullptr;
  std::unique_ptr<MapData> newMapData = nullptr;
  WindowState windowState;
  QPointer<QWidget> &w = windowState.window;

  if (options.hasPluginPath()) {
    pluginLoader = std::make_unique<DMFXAppPluginLoader>();
    const QString pluginOptions =
        options.hasPluginInputsDir() ? options.pluginInputsDir() : QString();
    if (!pluginLoader->loadPlugins(options.pluginPath(), pluginOptions)) {
      printPluginLoadDiagnostics(pluginLoader.get(), options.pluginPath());
      return FAILURE;
    }
  }

  if (options.isDiffMode()) {
    oldConfig = std::make_unique<MapConfig>();
    newConfig = std::make_unique<MapConfig>();
    options.configureOldDiffInput(*oldConfig);
    options.configureNewDiffInput(*newConfig);

    oldMapData = std::make_unique<MapData>(oldConfig.get());
    newMapData = std::make_unique<MapData>(newConfig.get());
    if (oldMapData->readBinaryMap() != SUCCESS ||
        newMapData->readBinaryMap() != SUCCESS) {
      logCriticalDiagnostic("DiffInputLoadFailed",
                            "Unable to load one or both diff inputs.");
      return FAILURE;
    }

    auto *diffWindow =
        new DiffWindow(oldConfig.get(), newConfig.get(), DInfo.get(),
                       oldMapData.get(), newMapData.get(), nullptr);
    if (!diffWindow->validateWindow()) {
      logCriticalDiagnostic("DiffWindowPreparationFailed",
                            "Failed to prepare diff window.");
      delete diffWindow;
      return FAILURE;
    }
    w = diffWindow;
  } else if (options.isELFDiffMode()) {
    oldConfig = std::make_unique<MapConfig>();
    newConfig = std::make_unique<MapConfig>();
    options.configureOldDiffInput(*oldConfig);
    options.configureNewDiffInput(*newConfig);

    oldMapData = std::make_unique<MapData>(oldConfig.get());
    newMapData = std::make_unique<MapData>(newConfig.get());
    if (oldMapData->readBinaryMap() != SUCCESS ||
        newMapData->readBinaryMap() != SUCCESS) {
      logCriticalDiagnostic("ELFDiffInputLoadFailed",
                            "Unable to load one or both ELF diff inputs.");
      return FAILURE;
    }

    auto *elfDiffWindow =
        new ELFDiffWindow(oldConfig.get(), newConfig.get(), DInfo.get(),
                          oldMapData.get(), newMapData.get(), nullptr);
    if (!elfDiffWindow->validateWindow()) {
      logCriticalDiagnostic("ELFDiffWindowPreparationFailed",
                            "Failed to prepare ELF diff window.");
      delete elfDiffWindow;
      return FAILURE;
    }
    w = elfDiffWindow;
  } else {
    if (options.isPluginViewMode()) {
      const std::vector<DMFXAppPlugin *> customPlugins =
          pluginLoader ? pluginLoader->plugins()
                       : std::vector<DMFXAppPlugin *>();
      if (customPlugins.empty()) {
        printPluginLoadDiagnostics(pluginLoader.get(), options.pluginPath());
        logCriticalDiagnostic(
            "PluginViewUnavailable",
            "--plugin-view was requested but no plugins were loaded.",
            {{"plugin_path", options.pluginPath().toStdString()}});
        return FAILURE;
      }

      DMFXAppPlugin *plugin = customPlugins.front();
      QWidget *pluginView = plugin->CreateView(config.get(), nullptr);
      if (!pluginView) {
        logCriticalDiagnostic("PluginViewCreationFailed",
                              "Failed to create plugin view.",
                              {{"plugin", plugin->GetTitle().toStdString()}});
        return FAILURE;
      }
      if (pluginView->windowTitle().isEmpty())
        pluginView->setWindowTitle(plugin->GetTitle());
      w = pluginView;
    } else {
      if (options.hasSingleInput()) {
        if (!options.configureSingleInput(*config))
          return FAILURE;
      } else {
        const QString mapFile = OpenMapFileDialog::getOpenMapFileName();
        config->setMapFileName(mapFile.toStdString());
      }

      // open and check map is viable.
      mapData = std::make_unique<MapData>(config.get());
      if (mapData->readBinaryMap() != SUCCESS) {
        logInputFileError(getPrimaryInputArgument(*config));
        return FAILURE;
      }
      if (options.emitHTML()) {
        QString dashboardPath;
        QString error;
        if (!emitHTMLDashboard(*config, *DInfo, *mapData,
                               options.dashboardInputPath(), dashboardPath,
                               error)) {
          logCriticalDiagnostic("HTMLDashboardExportFailed",
                                error.toStdString());
          return FAILURE;
        }
        std::cout << "DMFX dashboard: " << dashboardPath.toStdString()
                  << "/index.html\n";
        return SUCCESS;
      }
      if (options.isInputAnalysisMode()) {
        w = new InputAnalysisWindow(config.get(), DInfo.get(), mapData.get(),
                                    nullptr);
      } else {
        const std::vector<DMFXAppPlugin *> customPlugins =
            pluginLoader ? pluginLoader->plugins()
                         : std::vector<DMFXAppPlugin *>();
        w = new SummaryWindow(config.get(), DInfo.get(), mapData.get(),
                              customPlugins, nullptr);
      }
    }
  }

  if (options.hasInputAnalysisTreeTest()) {
    auto *inputAnalysisWindow = dynamic_cast<InputAnalysisWindow *>(w.data());
    if (!inputAnalysisWindow ||
        !options.runInputAnalysisTreeTest(*inputAnalysisWindow))
      return FAILURE;

    return SUCCESS;
  }

  QFile styleFile(":/StyleSheets/stylesheet.qss");
  if (styleFile.open(QFile::ReadOnly))
    a->setStyleSheet(QString::fromLatin1(styleFile.readAll().trimmed()));
  // Resize override if maximize directive is not rendered on windows.
  w->resize(QGuiApplication::primaryScreen()->availableGeometry().width(),
            QGuiApplication::primaryScreen()->availableGeometry().height());
  w->show();
  w->showMaximized();
  const int result = a->exec();
  if (T && config->showTimingStats()) {
    T->stop();
    DInfo->printTimers();
  }
  return result;
}

void messageHandler(QtMsgType type, const QMessageLogContext &context,
                    const QString &msg) {
  if (DMFX_RELEASE_BUILD &&
      (type == QtDebugMsg || type == QtInfoMsg || type == QtWarningMsg))
    return;

  DMFXInfo::LogDataType log;
  log.category = context.category ? context.category : "default";
  log.msg = msg.toStdString();
  log.date = QDateTime::currentDateTime().toString("yyyy-MM-dd ").toStdString();
  log.time = QDateTime::currentDateTime().toString("hh:mm:ss ").toStdString();
  log.source_file = context.file ? context.file : "";
  log.source_function = context.function ? context.function : "";
  log.source_line = context.line;
  log.message_type = static_cast<int>(type);
  if (DInfo)
    DInfo->recordLog(log);

  const char *severity = "DEBUG";
  switch (type) {
  case QtInfoMsg:
    severity = "INFO";
    break;
  case QtWarningMsg:
    severity = "WARNING";
    break;
  case QtCriticalMsg:
    severity = "CRITICAL";
    break;
  case QtFatalMsg:
    severity = "FATAL";
    break;
  case QtDebugMsg:
    break;
  }
  std::cerr << severity << " [" << log.category << "] " << log.msg;
  std::cerr << "\n";

  if (type == QtFatalMsg) {
    std::_Exit(EXIT_FAILURE);
  }
}
