// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include <dm/Layout/ViewHelp.h>

#include <QAction>
#include <QDialog>
#include <QDialogButtonBox>
#include <QIcon>
#include <QKeySequence>
#include <QPlainTextEdit>
#include <QToolBar>
#include <QVBoxLayout>

namespace DMFX {
namespace {

QString viewTitle(ViewHelpKind kind) {
  switch (kind) {
  case ViewHelpKind::Summary:
    return QStringLiteral("Summary");
  case ViewHelpKind::OutputSections:
    return QStringLiteral("Output Sections");
  case ViewHelpKind::InputSections:
    return QStringLiteral("Input Sections");
  case ViewHelpKind::Symbols:
    return QStringLiteral("Symbols");
  case ViewHelpKind::InputAnalysis:
    return QStringLiteral("Input Analysis");
  case ViewHelpKind::Rules:
    return QStringLiteral("Linker Script Rules");
  case ViewHelpKind::Segments:
    return QStringLiteral("Segments");
  case ViewHelpKind::LinkerScripts:
    return QStringLiteral("Linker Scripts");
  case ViewHelpKind::Search:
    return QStringLiteral("Search");
  case ViewHelpKind::Diff:
    return QStringLiteral("Diff");
  case ViewHelpKind::ELFDiff:
    return QStringLiteral("ELF Diff");
  case ViewHelpKind::ScratchPad:
    return QStringLiteral("Scratchpad");
  }
  return QStringLiteral("DMFX");
}

} // namespace

QString getViewHelpText(ViewHelpKind kind) {
  QString text;
  switch (kind) {
  case ViewHelpKind::Summary:
    text = QStringLiteral(R"(Overview
The Summary view is the starting point for analyzing a build. The pie chart groups section sizes by Code, Data, Read Only, BSS, Debug, and No Alloc. The information table shows metadata available from the loaded map and ELF.

Usage
- Check a category to include its slice; uncheck it to hide the slice. Select All toggles all categories. Debug is hidden initially.
- The displayed Total is the sum of the selected categories. This is section-size accounting, not the ELF file size or a memory-region capacity report.
- Code is executable content; Data is writable initialized content; Read Only is non-writable content; BSS is zero-initialized storage that need not occupy file bytes. Debug and No Alloc are not runtime allocated memory.
- Click a pie slice to open Output Sections filtered to that category. For input-only relocatable objects or archives, the slice opens filtered Input Sections instead.
- Use the toolbar to open Output Sections, Rules, Input Sections, Symbols, Input Analysis, Segments, or Linker Scripts. Some views depend on data recorded in the input.
- Use the information-table toggle to show or hide build metadata.
- Enter a name and click Search or press Enter. Unchecked Wildcard uses case-insensitive substring matching; checked Wildcard uses case-sensitive patterns such as *text* and ?. This is not regular-expression syntax.)");
    break;
  case ViewHelpKind::OutputSections:
    text = QStringLiteral(R"(Overview
Output sections are the linker-produced sections in the build. Use this view to identify the largest sections and inspect their input contributions.

Usage
- Sort by Size to find the largest sections. Addresses, ELF Type, Flags, alignment, and padding are shown when available.
- Flags help distinguish executable Code, writable Data, Read Only content, and BSS. Section sizes include BSS even when it occupies no file bytes.
- Click an output-section row to open Symbols filtered to that output section. Inspect contributing input sections in the Input Sections table.
- Filter Sections uses case-sensitive wildcard patterns (* and ?); Reset clears this local filter. The optional padding table and linker-script hierarchy provide additional recorded details.
- Remove Item enables selection checkboxes; Update View applies the selected exclusions to the analysis. These controls do not modify the input map or ELF.
- Navigate to Home, Symbols, Input Analysis, or Input Sections using the toolbar.
- Search opens matching names across views. Wildcard enables case-sensitive * and ? patterns; otherwise matching is a case-insensitive substring.
- A category filter may be applied when this view is opened from a Summary pie slice.)");
    break;
  case ViewHelpKind::InputSections:
    text = QStringLiteral(R"(Overview
Input sections are contributions from object files or archive members. This table helps locate which inputs contribute to a linked output section.

Usage
- Inspect section names, sizes, types, flags, originating files, and output-section associations where recorded.
- Sort by Size to identify large contributions. Input-section totals are not necessarily the ELF file size: padding, discarded content, and missing records can differ.
- Click an input-section row to inspect its symbols in a Symbols view scoped to that input section.
- Use Home, Output Sections, Symbols, and Input Analysis to navigate between analyses.
- Enter search text and click Search or press Enter. Wildcard uses case-sensitive * and ? patterns; unchecked uses a case-insensitive substring.)");
    break;
  case ViewHelpKind::Symbols:
    text = QStringLiteral(R"(Overview
The Symbols view lists resolved symbols from the map, or ELF symbols when available. It helps identify large functions and data objects.

Usage
- Sort by Size to locate the largest symbols. Inspect symbol names, addresses, binding, visibility, types, and input/output section associations where recorded.
- When opened from an input section, the view is scoped to that section; the window title indicates this context.
- Symbol sizes may overlap or be zero. Their sum is not a reliable measure of total memory usage; use section-level accounting for that purpose.
- Use Home, Output Sections, Input Sections, and Input Analysis to navigate.
- Enter a name and click Search or press Enter. Wildcard uses case-sensitive * and ? patterns; unchecked uses a case-insensitive substring.)");
    break;
  case ViewHelpKind::InputAnalysis:
    text = QStringLiteral(R"(Overview
Input Analysis groups size contributions by directories, object files, archives, and archive members, then shows the selected inputs' sections and symbols.

Usage
- Expand All Inputs to browse the directory and file hierarchy. Archive Inputs and Object File Inputs provide tabular alternatives.
- Select an input or directory to update the size pie chart and the Input Sections, Output Sections, and Symbols detail tabs. Directory totals aggregate their descendants.
- Click a pie slice to narrow the detail tables to a section category; changing the input selection resets the category filter.
- Display paths omit leading ./ and ../ components for readability; this does not rename or change the source files.
- Size information reflects recorded contributions, not filesystem file sizes or a complete memory-region capacity report.
- Use the toolbar for navigation or Search. Wildcard uses case-sensitive * and ? patterns; unchecked uses a case-insensitive substring.)");
    break;
  case ViewHelpKind::Rules:
    text = QStringLiteral(R"(Overview
Linker Script Rules shows how recorded linker-script rules match input sections and place them in output sections.

Usage
- Inspect the output-section name, rule text, and Matched Sections count. The count is the number of recorded input sections associated with the rule, not a byte size or symbol count.
- Select a rule to populate Matched Input Sections. Select a matched input section to inspect its symbols.
- Hover a rule to see its text and recorded origin.
- Filter Rules matches rule text with case-sensitive wildcard patterns (* and ?). Reset clears the filter.
- Empty rules and rules whose origin starts with Internal-LinkerScript are intentionally hidden. Hidden rules can still affect the linked output.
- Missing rules or zero matches can indicate that the relevant data was not recorded in the map.)");
    break;
  case ViewHelpKind::Segments:
    text = QStringLiteral(R"(Overview
Segments describe ELF program-header regions used when loading an image. They are not linker-script MEMORY regions.

Usage
- Inspect segment type, flags, file offset, virtual and physical addresses, file size, memory size, and alignment when available.
- File size describes stored bytes; memory size describes the segment's in-memory extent and can be larger because of zero-initialized storage.
- Click a segment row to open Output Sections filtered to that segment when associations are available.
- Sort by size or address to compare segments. Segments may overlap; adding their sizes need not equal total memory consumption.
- An empty table can mean the input has no program headers or the required map/ELF information is unavailable.
- Search opens matching names across views. Wildcard uses case-sensitive * and ? patterns; unchecked uses a case-insensitive substring.)");
    break;
  case ViewHelpKind::LinkerScripts:
    text = QStringLiteral(R"(Overview
Linker Scripts displays the recorded script hierarchy and script contents used by the linker.

Usage
- Expand the tree and click a script to display its contents. The content viewer is read-only.
- Contents depend on what the map recorded and what is available to DMFX; an unavailable-content message is not proof that the linker did not use that script.
- Enter text and click Search or press Enter to highlight occurrences in the displayed script. Wildcard supports * and ? patterns.
- Reset clears search highlights. Selecting a different script changes the displayed contents.
- Use the Rules view to inspect recorded input-section matches rather than inferring matches from script text alone.)");
    break;
  case ViewHelpKind::Search:
    text = QStringLiteral(R"(Overview
Search shows matching names in Symbols, Input Sections, Output Sections, and Segments simultaneously. Launch it from a view's toolbar Search controls.

Usage
- Enter a name in the originating toolbar and click Search or press Enter.
- Unchecked Wildcard finds case-insensitive substrings. Checked Wildcard uses case-sensitive wildcard patterns: * matches any sequence and ? matches one character. This is not regular-expression syntax.
- Matching applies to each table's name column, not all metadata columns.
- Sort the result tables and inspect sizes and recorded associations to compare matching entries.
- No visible rows means no matching recorded names; it does not prove the underlying binary has no relevant content.)");
    break;
  case ViewHelpKind::Diff:
    text = QStringLiteral(R"(Overview
Diff compares an old build with a new build using their loaded map data.

Usage
- Switch between Build Size Diff, Segments Diff, and Output Section Diff to compare totals and individual entries.
- Read Old and New values alongside the delta. Positive new-minus-old changes indicate growth; negative changes indicate shrinkage.
- Sort columns to identify large changes. Entries may be added, removed, or unchanged between builds.
- Compare like-for-like builds and data sources: missing records or different linker options can affect the comparison.
- Size changes describe recorded sections and segments, not necessarily filesystem ELF size or memory-region free space.)");
    break;
  case ViewHelpKind::ELFDiff:
    text = QStringLiteral(R"(Overview
ELF Diff compares the output sections, program headers, and symbols of two ELF inputs.

Usage
- Switch between Output Sections, Program Headers, and Symbols to inspect old/new values and differences.
- Sort by size or change to identify growth, shrinkage, added entries, and removed entries.
- Addresses and symbol availability can change because of layout, stripping, or toolchain differences; compare equivalent build configurations.
- BSS contributes to memory size without necessarily contributing file bytes. Overlapping symbols and segments should not be summed as total memory usage.)");
    break;
  case ViewHelpKind::ScratchPad:
    text = QStringLiteral(R"(Overview
Scratchpad is a dockable notes panel shared across DMFX windows for recording analysis findings.

Usage
- Open Scratchpad from a view toolbar and write Markdown notes in the editor.
- Notes are synchronized across open Scratchpad panels. Move or close the dock without changing the input map or ELF.
- Captured images can be included in the notes when using DMFX's capture controls.
- Click Save Markdown to choose a destination and persist the notes. In-memory notes are not automatically saved when DMFX exits.)");
    break;
  }
  return QStringLiteral("DMFX - ") + viewTitle(kind) + QStringLiteral("\n\n") +
         text + QStringLiteral(R"(

Common controls
- Click Help for guidance; F1 opens the containing DMFX view's help. Close the dialog with Close or Escape.
- In tables, click a column heading to sort. Where offered, a header's X hides the column and the column visibility menu restores it.
- Scratchpad opens shared analysis notes; Save Markdown saves those notes to disk.
- Availability of fields and detail views depends on the loaded map, ELF, or archive. Blank or zero values can reflect missing recorded information.)");
}

void showViewHelpDialog(QWidget *window, const QString &title,
                        const QString &text) {
  QDialog dialog(window);
  dialog.setObjectName(QStringLiteral("ViewHelpDialog"));
  dialog.setWindowTitle(QObject::tr("DMFX Help - %1").arg(title));
  dialog.resize(720, 560);
  auto *layout = new QVBoxLayout(&dialog);
  auto *content = new QPlainTextEdit(&dialog);
  content->setObjectName(QStringLiteral("ViewHelpText"));
  content->setReadOnly(true);
  content->setPlainText(text);
  layout->addWidget(content);
  auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
  QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog,
                   &QDialog::reject);
  layout->addWidget(buttons);
  dialog.exec();
}

QAction *addViewHelpAction(QToolBar *toolbar, QWidget *window,
                           ViewHelpKind kind) {
  if (!toolbar || !window)
    return nullptr;
  auto *action = toolbar->addAction(QIcon(QStringLiteral(":/Icons/help.png")),
                                    QObject::tr("&Help"));
  action->setObjectName(QStringLiteral("ViewHelpAction"));
  action->setToolTip(QObject::tr("Help for %1 (F1)").arg(viewTitle(kind)));
  action->setShortcut(QKeySequence(Qt::Key_F1));
  action->setShortcutContext(Qt::WindowShortcut);
  window->addAction(action);
  QObject::connect(action, &QAction::triggered, window, [window, kind]() {
    showViewHelpDialog(window, viewTitle(kind), getViewHelpText(kind));
  });
  return action;
}

} // namespace DMFX
