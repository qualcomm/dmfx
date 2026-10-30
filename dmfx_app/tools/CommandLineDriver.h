//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DMFX_APP_TOOLS_COMMANDLINEDRIVER_H
#define DMFX_APP_TOOLS_COMMANDLINEDRIVER_H

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QString>
#include <optional>

class QCoreApplication;

namespace DMFX {

class InputAnalysisWindow;
class MapConfig;

namespace CommandLine {

enum class LaunchMode { Summary, InputAnalysis, Diff, ELFDiff, PluginView };

class CommandLineOptions final {
public:
  LaunchMode launchMode() const;
  bool isSummaryMode() const;
  bool isInputAnalysisMode() const;
  bool isDiffMode() const;
  bool isELFDiffMode() const;
  bool isPluginViewMode() const;

  bool hasPluginPath() const;
  const QString &pluginPath() const;
  bool hasPluginInputsDir() const;
  const QString &pluginInputsDir() const;

  bool hasSingleInput() const;
  bool emitHTML() const;
  QString dashboardInputPath() const;
  bool configureSingleInput(MapConfig &config) const;
  void configureOldDiffInput(MapConfig &config) const;
  void configureNewDiffInput(MapConfig &config) const;

  bool hasInputAnalysisTreeTest() const;
  bool runInputAnalysisTreeTest(DMFX::InputAnalysisWindow &window) const;

private:
  friend class Driver;

  LaunchMode SelectedLaunchMode = LaunchMode::Summary;
  QString MapFilePath;
  QString TextMapFilePath;
  QString GnuMapFilePath;
  QString ArchiveFilePath;
  QString ELFFilePath;
  QString OldMapFilePath;
  QString NewMapFilePath;
  QString OldELFFilePath;
  QString NewELFFilePath;
  QString PluginPath;
  QString PluginInputsDir;
  bool DumpInputAnalysisTree = false;
  bool EmitHTML = false;
};

class Driver final {
public:
  explicit Driver(const QCoreApplication &application);

  Driver(const Driver &) = delete;
  Driver &operator=(const Driver &) = delete;

  std::optional<CommandLineOptions> parseCommandLineOptions();

private:
  static constexpr const char *helpOption = "help";
  static constexpr const char *mapFileOption = "map-file";
  static constexpr const char *textMapOption = "text-map";
  static constexpr const char *gnuMapOption = "gnu-map";
  static constexpr const char *archiveOption = "archive";
  static constexpr const char *elfOption = "elf";
  static constexpr const char *inputAnalysisOption = "input-analysis";
  static constexpr const char *dumpInputAnalysisTreeOption =
      "dump-input-analysis-tree";
  static constexpr const char *diffOption = "diff";
  static constexpr const char *elfDiffOption = "elf-diff";
  static constexpr const char *mapFileOldOption = "map-file-old";
  static constexpr const char *mapFileNewOption = "map-file-new";
  static constexpr const char *elfOldOption = "elf-old";
  static constexpr const char *elfNewOption = "elf-new";
  static constexpr const char *summaryOption = "summary";
  static constexpr const char *dashboardOption = "dashboard";
  static constexpr const char *pluginViewOption = "plugin-view";
  static constexpr const char *pluginPathOption = "plugin-path";
  static constexpr const char *pluginInputsDirOption = "plugin-inputs-dir";

  static QString optionName(const char *name);
  static QString optionDisplayName(const char *name);
  static QCommandLineOption makeFlagOption(const char *name,
                                           const QString &description);
  static QCommandLineOption makePathOption(const char *name,
                                           const QString &description);
  static bool hasAnyPath(const QString &first, const QString &second);
  static void printCommandLineError(const QString &message);

  void configureCommandLineParser();
  void addFlagOption(const char *name, const QString &description);
  void addPathOption(const char *name, const QString &description);
  bool isSet(const char *name) const;
  QString value(const char *name) const;
  std::optional<QString> readOptionalPath(const char *name) const;
  bool readPathOptions(CommandLineOptions &options) const;
  bool readInputAnalysisTestOptions(CommandLineOptions &options) const;
  bool readLaunchMode(CommandLineOptions &options) const;
  std::optional<CommandLineOptions>
  validateOptions(const CommandLineOptions &options) const;
  std::optional<CommandLineOptions>
  commandLineError(const QString &message) const;

  const QCoreApplication &Application;
  QCommandLineParser Parser;
};

} // namespace CommandLine
} // namespace DMFX

#endif // DMFX_APP_TOOLS_COMMANDLINEDRIVER_H
