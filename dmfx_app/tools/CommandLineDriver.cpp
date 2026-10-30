//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include "CommandLineDriver.h"

#include "text2binarymap.h"

#include <QCoreApplication>
#include <dm/Config/MapConfig.h>
#include <dm/Layout/InputAnalysisWindow.h>
#include <dm/Support/Logger.h>
#include <filesystem>
#include <iostream>
#include <system_error>
#include <vector>

namespace DMFX::CommandLine {

namespace {

void printInputFileError(const char *option, const QString &path) {
  const std::string inputPath = path.toStdString();
  std::error_code error;
  DMFX::Logger logger;
  if (!std::filesystem::exists(inputPath, error) && !error) {
    logger.CriticalDiagnostic("InputFileNotFound", "Input file was not found.",
                              {{"option", option}, {"path", inputPath}});
    return;
  }

  std::vector<DMFX::Logger::DiagnosticField> fields = {{"option", option},
                                                       {"path", inputPath}};
  if (error)
    fields.push_back({"filesystem_error", error.message()});
  logger.CriticalDiagnostic("InputFileInvalid",
                            "Input file is invalid or unreadable.", fields);
}

} // namespace

LaunchMode CommandLineOptions::launchMode() const { return SelectedLaunchMode; }

bool CommandLineOptions::emitHTML() const { return EmitHTML; }

QString CommandLineOptions::dashboardInputPath() const {
  for (const QString &path : {MapFilePath, TextMapFilePath, GnuMapFilePath,
                              ArchiveFilePath, ELFFilePath}) {
    if (!path.isEmpty())
      return path;
  }
  return QString();
}

bool CommandLineOptions::isSummaryMode() const {
  return SelectedLaunchMode == LaunchMode::Summary;
}

bool CommandLineOptions::isInputAnalysisMode() const {
  return SelectedLaunchMode == LaunchMode::InputAnalysis;
}

bool CommandLineOptions::isDiffMode() const {
  return SelectedLaunchMode == LaunchMode::Diff;
}

bool CommandLineOptions::isELFDiffMode() const {
  return SelectedLaunchMode == LaunchMode::ELFDiff;
}

bool CommandLineOptions::isPluginViewMode() const {
  return SelectedLaunchMode == LaunchMode::PluginView;
}

bool CommandLineOptions::hasPluginPath() const { return !PluginPath.isEmpty(); }

const QString &CommandLineOptions::pluginPath() const { return PluginPath; }

bool CommandLineOptions::hasPluginInputsDir() const {
  return !PluginInputsDir.isEmpty();
}

const QString &CommandLineOptions::pluginInputsDir() const {
  return PluginInputsDir;
}

bool CommandLineOptions::hasSingleInput() const {
  return !MapFilePath.isEmpty() || !TextMapFilePath.isEmpty() ||
         !GnuMapFilePath.isEmpty() || !ArchiveFilePath.isEmpty() ||
         !ELFFilePath.isEmpty();
}

bool CommandLineOptions::configureSingleInput(MapConfig &config) const {
  std::string mapFilePath = MapFilePath.toStdString();
  if (!TextMapFilePath.isEmpty() &&
      !createBinaryMap(TextMapFilePath.toStdString(), mapFilePath, std::cerr,
                       MapInputFormat::EldText)) {
    printInputFileError("--text-map", TextMapFilePath);
    return false;
  }
  if (!GnuMapFilePath.isEmpty() &&
      !createBinaryMap(GnuMapFilePath.toStdString(), mapFilePath, std::cerr,
                       MapInputFormat::GnuLdBfd)) {
    printInputFileError("--gnu-map", GnuMapFilePath);
    return false;
  }

  if (!mapFilePath.empty())
    config.setMapFileName(mapFilePath);
  if (!ArchiveFilePath.isEmpty())
    config.setArchiveFileName(ArchiveFilePath.toStdString());
  if (!ELFFilePath.isEmpty())
    config.setELFFileName(ELFFilePath.toStdString());
  return true;
}

void CommandLineOptions::configureOldDiffInput(MapConfig &config) const {
  if (isDiffMode())
    config.setMapFileName(OldMapFilePath.toStdString());
  if (!OldELFFilePath.isEmpty())
    config.setELFFileName(OldELFFilePath.toStdString());
}

void CommandLineOptions::configureNewDiffInput(MapConfig &config) const {
  if (isDiffMode())
    config.setMapFileName(NewMapFilePath.toStdString());
  if (!NewELFFilePath.isEmpty())
    config.setELFFileName(NewELFFilePath.toStdString());
}

bool CommandLineOptions::hasInputAnalysisTreeTest() const {
  return DumpInputAnalysisTree;
}

bool CommandLineOptions::runInputAnalysisTreeTest(
    DMFX::InputAnalysisWindow &window) const {
  if (!window.validateWindow()) {
    DMFX::Logger logger;
    logger.CriticalDiagnostic("InputAnalysisWindowPreparationFailed",
                              "Failed to prepare input analysis window.");
    return false;
  }

  if (DumpInputAnalysisTree)
    std::cout << window.dumpInputTreeForTesting().toStdString();

  return true;
}

Driver::Driver(const QCoreApplication &application) : Application(application) {
  configureCommandLineParser();
}

std::optional<CommandLineOptions> Driver::parseCommandLineOptions() {
  if (!Parser.parse(Application.arguments()))
    return commandLineError(Parser.errorText());

  if (isSet(helpOption))
    Parser.showHelp(/*exitCode*/ 0);

  if (!Parser.positionalArguments().empty())
    return commandLineError("Positional input is not supported. Use "
                            "--map-file, --text-map, --gnu-map, --archive, "
                            "or --elf.");

  CommandLineOptions options;
  options.EmitHTML = isSet(dashboardOption);
  if (!readPathOptions(options))
    return std::nullopt;

  if (!readInputAnalysisTestOptions(options))
    return std::nullopt;

  if (!readLaunchMode(options))
    return std::nullopt;

  return validateOptions(options);
}

QString Driver::optionName(const char *name) {
  return QString::fromLatin1(name);
}

QString Driver::optionDisplayName(const char *name) {
  return QStringLiteral("--") + optionName(name);
}

QCommandLineOption Driver::makeFlagOption(const char *name,
                                          const QString &description) {
  return QCommandLineOption(QStringList() << optionName(name), description);
}

QCommandLineOption Driver::makePathOption(const char *name,
                                          const QString &description) {
  return QCommandLineOption(QStringList() << optionName(name), description,
                            QStringLiteral("path"));
}

bool Driver::hasAnyPath(const QString &first, const QString &second) {
  return !first.isEmpty() || !second.isEmpty();
}

void Driver::printCommandLineError(const QString &message) {
  DMFX::Logger logger;
  logger.CriticalDiagnostic("CommandLineInvalid", message.toStdString());
  logger.InfoLogger("Use --help to see available options.");
}

void Driver::configureCommandLineParser() {
  Parser.setApplicationDescription("DMFX GUI");
  Parser.setSingleDashWordOptionMode(QCommandLineParser::ParseAsLongOptions);
  Parser.addHelpOption();

  addPathOption(mapFileOption, "Path to a binary map file.");
  addPathOption(textMapOption,
                "Path to an ELD text map. Converts to a binary map before "
                "loading views.");
  addPathOption(gnuMapOption,
                "Path to a GNU ld.bfd map. Converts to a binary map before "
                "loading views.");
  addPathOption(archiveOption, "Path to a static archive (.a) file.");
  addPathOption(elfOption, "Path to an ELF file.");
  addFlagOption(inputAnalysisOption, "Open the input analysis view.");
  addFlagOption(dumpInputAnalysisTreeOption,
                "Dump the input analysis input-file tree and exit.");
  addFlagOption(diffOption, "Open DMFX in diff mode.");
  addFlagOption(elfDiffOption, "Open DMFX in ELF diff mode.");
  addPathOption(mapFileOldOption, "Path to the old binary map file.");
  addPathOption(mapFileNewOption, "Path to the new binary map file.");
  addPathOption(elfOldOption, "Path to the old ELF file.");
  addPathOption(elfNewOption, "Path to the new ELF file.");
  addFlagOption(summaryOption, "Open DMFX in Summary view mode.");
  addFlagOption(dashboardOption, "Emit an offline HTML dashboard in "
                                 "dmfx_<input filename>_dashboard and exit.");
  addFlagOption(pluginViewOption,
                "Open the first loaded DMFX app plugin view directly.");
  addPathOption(pluginPathOption,
                "Path to a DMFX app plugin shared library or a directory "
                "containing DMFX app plugin shared libraries.");
  addPathOption(pluginInputsDirOption,
                "Path to plugin-specific input files (for plugins that "
                "consume external input data).");
}

void Driver::addFlagOption(const char *name, const QString &description) {
  Parser.addOption(makeFlagOption(name, description));
}

void Driver::addPathOption(const char *name, const QString &description) {
  Parser.addOption(makePathOption(name, description));
}

bool Driver::isSet(const char *name) const {
  return Parser.isSet(optionName(name));
}

QString Driver::value(const char *name) const {
  return Parser.value(optionName(name));
}

std::optional<QString> Driver::readOptionalPath(const char *name) const {
  if (!isSet(name))
    return QString();

  const QString path = value(name);
  if (path.isEmpty()) {
    printCommandLineError(optionDisplayName(name) +
                          QStringLiteral(" requires a non-empty path."));
    return std::nullopt;
  }
  return path;
}

bool Driver::readPathOptions(CommandLineOptions &options) const {
  const auto mapFilePath = readOptionalPath(mapFileOption);
  const auto textMapFilePath = readOptionalPath(textMapOption);
  const auto gnuMapFilePath = readOptionalPath(gnuMapOption);
  const auto archiveFilePath = readOptionalPath(archiveOption);
  const auto elfFilePath = readOptionalPath(elfOption);
  const auto oldMapFilePath = readOptionalPath(mapFileOldOption);
  const auto newMapFilePath = readOptionalPath(mapFileNewOption);
  const auto oldElfFilePath = readOptionalPath(elfOldOption);
  const auto newElfFilePath = readOptionalPath(elfNewOption);
  const auto pluginPath = readOptionalPath(pluginPathOption);
  const auto pluginInputsDir = readOptionalPath(pluginInputsDirOption);

  if (!mapFilePath || !textMapFilePath || !gnuMapFilePath || !archiveFilePath ||
      !elfFilePath || !oldMapFilePath || !newMapFilePath || !oldElfFilePath ||
      !newElfFilePath || !pluginPath || !pluginInputsDir)
    return false;

  options.MapFilePath = *mapFilePath;
  options.TextMapFilePath = *textMapFilePath;
  options.GnuMapFilePath = *gnuMapFilePath;
  options.ArchiveFilePath = *archiveFilePath;
  options.ELFFilePath = *elfFilePath;
  options.OldMapFilePath = *oldMapFilePath;
  options.NewMapFilePath = *newMapFilePath;
  options.OldELFFilePath = *oldElfFilePath;
  options.NewELFFilePath = *newElfFilePath;
  options.PluginPath = *pluginPath;
  options.PluginInputsDir = *pluginInputsDir;
  return true;
}

bool Driver::readInputAnalysisTestOptions(CommandLineOptions &options) const {
  options.DumpInputAnalysisTree = isSet(dumpInputAnalysisTreeOption);
  return true;
}

bool Driver::readLaunchMode(CommandLineOptions &options) const {
  const bool summaryModeRequested = isSet(summaryOption);
  const bool inputAnalysisModeRequested = isSet(inputAnalysisOption);
  const bool diffModeRequested = isSet(diffOption);
  const bool elfDiffModeRequested = isSet(elfDiffOption);
  const bool pluginViewModeRequested = isSet(pluginViewOption);
  const int requestedViewModeCount =
      (summaryModeRequested ? 1 : 0) + (inputAnalysisModeRequested ? 1 : 0) +
      (diffModeRequested ? 1 : 0) + (elfDiffModeRequested ? 1 : 0) +
      (pluginViewModeRequested ? 1 : 0);

  if (requestedViewModeCount > 1) {
    commandLineError("Only one view flag can be specified: --summary, "
                     "--input-analysis, --diff, --elf-diff, or --plugin-view.");
    return false;
  }

  if (diffModeRequested)
    options.SelectedLaunchMode = LaunchMode::Diff;
  else if (elfDiffModeRequested)
    options.SelectedLaunchMode = LaunchMode::ELFDiff;
  else if (pluginViewModeRequested)
    options.SelectedLaunchMode = LaunchMode::PluginView;
  else if (inputAnalysisModeRequested)
    options.SelectedLaunchMode = LaunchMode::InputAnalysis;
  else
    options.SelectedLaunchMode = LaunchMode::Summary;
  return true;
}

std::optional<CommandLineOptions>
Driver::validateOptions(const CommandLineOptions &options) const {
  if (options.emitHTML()) {
    if (!options.hasSingleInput())
      return commandLineError("--dashboard requires --map-file, --text-map, "
                              "--gnu-map, --archive, or --elf.");
    if (options.isDiffMode() || options.isELFDiffMode() ||
        options.isPluginViewMode() || options.hasPluginPath())
      return commandLineError("--dashboard supports built-in single-input "
                              "views, not diff or plugin modes.");
    if (options.hasInputAnalysisTreeTest())
      return commandLineError("--dashboard cannot be combined with "
                              "--dump-input-analysis-tree.");
  }

  if (options.hasInputAnalysisTreeTest() &&
      options.SelectedLaunchMode != LaunchMode::InputAnalysis)
    return commandLineError("Input analysis tree test options require "
                            "--input-analysis.");

  if (!options.PluginPath.isEmpty() &&
      options.SelectedLaunchMode != LaunchMode::Summary &&
      options.SelectedLaunchMode != LaunchMode::PluginView)
    return commandLineError(
        "--plugin-path requires --summary or --plugin-view.");

  if (!options.PluginInputsDir.isEmpty() && options.PluginPath.isEmpty())
    return commandLineError("--plugin-inputs-dir requires --plugin-path.");

  if (options.SelectedLaunchMode == LaunchMode::PluginView &&
      options.PluginPath.isEmpty())
    return commandLineError("--plugin-view requires --plugin-path.");

  const int mapInputCount = (!options.MapFilePath.isEmpty() ? 1 : 0) +
                            (!options.TextMapFilePath.isEmpty() ? 1 : 0) +
                            (!options.GnuMapFilePath.isEmpty() ? 1 : 0) +
                            (!options.ArchiveFilePath.isEmpty() ? 1 : 0);
  if (mapInputCount > 1)
    return commandLineError(
        "--map-file, --text-map, --gnu-map, and --archive are mutually "
        "exclusive.");

  switch (options.SelectedLaunchMode) {
  case LaunchMode::Summary:
  case LaunchMode::InputAnalysis:
    if (hasAnyPath(options.OldMapFilePath, options.NewMapFilePath) ||
        hasAnyPath(options.OldELFFilePath, options.NewELFFilePath))
      return commandLineError("Old/new inputs require --diff or --elf-diff.");
    break;
  case LaunchMode::Diff:
    if (hasAnyPath(options.MapFilePath, options.TextMapFilePath) ||
        !options.GnuMapFilePath.isEmpty() ||
        !options.ArchiveFilePath.isEmpty() || !options.ELFFilePath.isEmpty())
      return commandLineError(
          "--diff cannot be combined with --map-file, --text-map, --gnu-map, "
          "--archive, or --elf.");
    if (options.OldMapFilePath.isEmpty() || options.NewMapFilePath.isEmpty())
      return commandLineError("--diff requires both --map-file-old and "
                              "--map-file-new.");
    if (hasAnyPath(options.OldELFFilePath, options.NewELFFilePath) &&
        (options.OldELFFilePath.isEmpty() || options.NewELFFilePath.isEmpty()))
      return commandLineError("--diff requires both --elf-old and --elf-new "
                              "when either ELF input is provided.");
    break;
  case LaunchMode::ELFDiff:
    if (hasAnyPath(options.MapFilePath, options.TextMapFilePath) ||
        !options.GnuMapFilePath.isEmpty() ||
        !options.ArchiveFilePath.isEmpty() || !options.ELFFilePath.isEmpty())
      return commandLineError("--elf-diff cannot be combined with --map-file, "
                              "--text-map, --gnu-map, --archive, or --elf.");
    if (hasAnyPath(options.OldMapFilePath, options.NewMapFilePath))
      return commandLineError("--elf-diff cannot be combined with "
                              "--map-file-old or --map-file-new.");
    if (options.OldELFFilePath.isEmpty() || options.NewELFFilePath.isEmpty())
      return commandLineError("--elf-diff requires both --elf-old and "
                              "--elf-new.");
    break;
  case LaunchMode::PluginView:
    if (options.hasSingleInput())
      return commandLineError("--plugin-view cannot be combined with "
                              "--map-file, --text-map, --gnu-map, --archive, "
                              "or --elf.");
    if (hasAnyPath(options.OldMapFilePath, options.NewMapFilePath) ||
        hasAnyPath(options.OldELFFilePath, options.NewELFFilePath))
      return commandLineError(
          "--plugin-view cannot be combined with old/new diff inputs.");
    break;
  }

  return options;
}

std::optional<CommandLineOptions>
Driver::commandLineError(const QString &message) const {
  printCommandLineError(message);
  return std::nullopt;
}

} // namespace DMFX::CommandLine
