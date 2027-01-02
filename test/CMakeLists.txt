set(TEST_ARGS "")

find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)
find_package(Qt6 REQUIRED COMPONENTS Core Widgets)
find_package(Threads REQUIRED)

find_package(GTest CONFIG QUIET)
if(NOT TARGET GTest::gtest)
  include(FetchContent)
  set(INSTALL_GTEST OFF)
  set(BUILD_GMOCK OFF)
  if(WIN32)
    set(gtest_force_shared_crt ON)
  endif()
  FetchContent_Declare(
    googletest
    URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.17.0
    URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c)
  FetchContent_MakeAvailable(googletest)
endif()

add_library(dmfx-test-main STATIC Utils/gtest_main.cpp)
target_link_libraries(dmfx-test-main PUBLIC GTest::gtest)

add_library(dmfx-qt-test-main STATIC Utils/gtest_main.cpp)
target_compile_definitions(dmfx-qt-test-main PRIVATE DMFX_TEST_QT_CORE)
target_link_libraries(dmfx-qt-test-main PUBLIC GTest::gtest Qt6::Core)

add_library(dmfx-gui-test-main STATIC Utils/gtest_main.cpp)
target_compile_definitions(dmfx-gui-test-main PRIVATE DMFX_TEST_QT_WIDGETS)
target_link_libraries(dmfx-gui-test-main PUBLIC GTest::gtest DMFXConfig)
target_include_directories(dmfx-gui-test-main
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include)

find_program(FILECHECK_EXECUTABLE
             NAMES FileCheck
             HINTS "${LLVM_TOOLS_BINARY_DIR}"
             PATHS /usr/lib/llvm-18/bin /usr/lib/llvm-17/bin
                   /usr/lib/llvm-16/bin /usr/lib/llvm-15/bin
             REQUIRED)
if(NOT TARGET FileCheck)
  add_executable(FileCheck IMPORTED GLOBAL)
  set_target_properties(FileCheck PROPERTIES IMPORTED_LOCATION
                                               "${FILECHECK_EXECUTABLE}")
endif()

set(DMFX_LIT_RUNTIME_PATHS "")
if(WIN32)
  get_filename_component(DMFX_LLVM_PACKAGE_ROOT "${LLVM_DIR}/../../.."
                         ABSOLUTE)
  list(APPEND DMFX_LIT_RUNTIME_PATHS
       "${CMAKE_BINARY_DIR}/dmfx_app/lib/Plugin"
       "${CMAKE_BINARY_DIR}/dmfx_app/tools"
       "${CMAKE_BINARY_DIR}/dmfx_plugin"
       "${CMAKE_CURRENT_BINARY_DIR}"
       "${DMFX_LLVM_BIN_DIR}"
       "${DMFX_LLVM_PACKAGE_ROOT}/bin"
       "${QT_INSTALL_LOCATION}/bin"
       "${TOOLCHAIN_PATH}/bin")
endif()

configure_file(dmfx-lit.py.in dmfx-lit.py @ONLY)
configure_file(lit.site.cfg.in lit.site.cfg.py @ONLY)

add_executable(text-map-to-binary-converter-test
               Utils/text_map_to_binary_converter_test.cpp)
target_include_directories(text-map-to-binary-converter-test
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
target_link_libraries(text-map-to-binary-converter-test PRIVATE DMFXCore)

add_executable(gnu-map-to-binary-converter-test
               Utils/gnu_map_to_binary_converter_test.cpp)
target_include_directories(gnu-map-to-binary-converter-test
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
target_link_libraries(gnu-map-to-binary-converter-test PRIVATE DMFXCore)

add_executable(archive-reader-test
               Utils/archive_reader_test.cpp)
target_include_directories(archive-reader-test
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
target_link_libraries(archive-reader-test PRIVATE DMFXCore)

add_executable(logger-probe Utils/logger_probe.cpp)
target_include_directories(logger-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include)
target_link_libraries(logger-probe PRIVATE DMFXSupport)

add_library(dmfx-shutdown-entry OBJECT
            ${CMAKE_SOURCE_DIR}/dmfx_app/tools/main.cpp)
target_compile_definitions(dmfx-shutdown-entry PRIVATE main=dmfxApplicationMain)
target_include_directories(dmfx-shutdown-entry
                           PUBLIC ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                  ${BITSERY_INCLUDE_DIR})
target_link_libraries(dmfx-shutdown-entry
                      PUBLIC DMFXCore DMFXLayout DMFXCharts
                             text2binarymap-support DMFXW)
add_executable(dmfx-shutdown-probe
               Utils/dmfx_shutdown_probe.cpp
               ${CMAKE_SOURCE_DIR}/dmfx_app/tools/CommandLineDriver.cpp
               ${CMAKE_SOURCE_DIR}/dmfx_app/tools/HTMLDashboard.cpp
               ${CMAKE_SOURCE_DIR}/dmfx_app/tools/HTMLDashboardData.cpp
               ${CMAKE_SOURCE_DIR}/dmfx_app/include/dm/Resources/resources.qrc)
set_target_properties(dmfx-shutdown-probe PROPERTIES AUTORCC ON)
target_link_libraries(dmfx-shutdown-probe PRIVATE dmfx-shutdown-entry
                                                Threads::Threads)

add_executable(view-help-probe Utils/view_help_probe.cpp)
target_include_directories(view-help-probe PRIVATE
                           ${CMAKE_SOURCE_DIR}/dmfx_app/include
                           ${BITSERY_INCLUDE_DIR})
target_link_libraries(view-help-probe PRIVATE DMFXLayout DMFXCharts)

add_executable(gui-optimizations-probe Utils/gui_optimizations_probe.cpp)
target_include_directories(gui-optimizations-probe PRIVATE
                           ${CMAKE_SOURCE_DIR}/dmfx_app/include
                           ${BITSERY_INCLUDE_DIR})
target_link_libraries(gui-optimizations-probe PRIVATE DMFXLayout DMFXCharts)

add_executable(elf-diff-probe Utils/elf_diff_probe.cpp)
target_include_directories(elf-diff-probe PRIVATE
                           ${CMAKE_SOURCE_DIR}/dmfx_app/include
                           ${BITSERY_INCLUDE_DIR})
target_link_libraries(elf-diff-probe PRIVATE DMFXLayout DMFXCharts)

add_executable(output-section-diff-probe Utils/output_section_diff_probe.cpp)
target_include_directories(output-section-diff-probe PRIVATE
                           ${CMAKE_SOURCE_DIR}/dmfx_app/include
                           ${BITSERY_INCLUDE_DIR})
target_link_libraries(output-section-diff-probe PRIVATE DMFXLayout DMFXCharts)

add_executable(gui-performance-probe Utils/gui_performance_probe.cpp)
target_include_directories(gui-performance-probe PRIVATE
                           ${CMAKE_SOURCE_DIR}/dmfx_app/include
                           ${BITSERY_INCLUDE_DIR})
target_link_libraries(gui-performance-probe PRIVATE DMFXLayout DMFXCharts)

add_executable(html-dashboard-data-probe Utils/html_dashboard_data_probe.cpp)
target_include_directories(html-dashboard-data-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
target_link_libraries(html-dashboard-data-probe PRIVATE DMFXLayout DMFXCharts)

add_executable(memory-report-data-probe Utils/memory_report_data_probe.cpp)
target_include_directories(memory-report-data-probe PRIVATE
                           ${CMAKE_SOURCE_DIR}/dmfx_app/include
                           ${BITSERY_INCLUDE_DIR})
target_link_libraries(memory-report-data-probe PRIVATE DMFXCore)

add_executable(mapdata-api-probe Utils/mapdata_api_probe.cpp)
message(VERBOSE
        "DMFX: adding mapdata-api-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(mapdata-api-probe PRIVATE
                           ${CMAKE_SOURCE_DIR}/dmfx_app/include
                           ${BITSERY_INCLUDE_DIR})
message(VERBOSE "DMFX: adding mapdata-api-probe link dependencies: DMFXCore")
target_link_libraries(mapdata-api-probe PRIVATE DMFXCore)

add_executable(size-summary-pie-chart-probe
               Utils/size_summary_pie_chart_probe.cpp)
message(VERBOSE
        "DMFX: adding size-summary-pie-chart-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(size-summary-pie-chart-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFX: adding size-summary-pie-chart-probe link dependencies: DMFXCharts")
target_link_libraries(size-summary-pie-chart-probe PRIVATE DMFXCharts)

add_executable(input-analysis-tree-probe
               Utils/input_analysis_tree_probe.cpp)
message(VERBOSE
        "DMFX: adding input-analysis-tree-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(input-analysis-tree-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFX: adding input-analysis-tree-probe link dependencies: DMFXLayout;DMFXCharts;DMFXLayout")
target_link_libraries(input-analysis-tree-probe PRIVATE DMFXLayout
                                                        DMFXCharts
                                                        DMFXLayout)

add_executable(linker-script-file-view-probe
               Utils/linker_script_file_view_probe.cpp)
target_include_directories(linker-script-file-view-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
target_link_libraries(linker-script-file-view-probe PRIVATE DMFXLayout
                                                            DMFXCharts
                                                            DMFXWidgets)

add_executable(maptableview-columns-probe
               Utils/maptableview_columns_probe.cpp)
target_include_directories(maptableview-columns-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
target_link_libraries(maptableview-columns-probe PRIVATE DMFXWidgets)

add_executable(copy-on-right-click-probe
               Utils/copy_on_right_click_probe.cpp)
target_include_directories(copy-on-right-click-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include)
target_link_libraries(copy-on-right-click-probe PRIVATE DMFXCharts DMFXWidgets)

add_executable(empty-view-notice-probe
               Utils/empty_view_notice_probe.cpp)
target_include_directories(empty-view-notice-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include)
target_link_libraries(empty-view-notice-probe PRIVATE DMFXLayout DMFXCharts)

add_executable(capture-scratchpad-probe
               Utils/capture_scratchpad_probe.cpp)
target_include_directories(capture-scratchpad-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
target_link_libraries(capture-scratchpad-probe PRIVATE DMFXLayout DMFXSupport)

add_executable(symbols-view-probe Utils/symbols_view_probe.cpp)
message(VERBOSE
        "DMFX: adding symbols-view-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(symbols-view-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFX: adding symbols-view-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(symbols-view-probe PRIVATE DMFXLayout DMFXCharts
                                                  DMFXWidgets)

add_executable(output-section-symbols-probe
               Utils/output_section_symbols_probe.cpp)
message(VERBOSE
        "DMFX: adding output-section-symbols-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(output-section-symbols-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFX: adding output-section-symbols-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(output-section-symbols-probe PRIVATE DMFXLayout
                                                           DMFXCharts
                                                           DMFXWidgets)

add_executable(rules-view-probe
               Utils/rules_view_probe.cpp)
message(VERBOSE
        "DMFX: adding rules-view-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(rules-view-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFX: adding rules-view-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(rules-view-probe PRIVATE DMFXLayout
                                               DMFXCharts
                                               DMFXWidgets)

add_executable(input-section-symbols-probe
               Utils/input_section_symbols_probe.cpp)
message(VERBOSE
        "DMFX: adding input-section-symbols-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(input-section-symbols-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFX: adding input-section-symbols-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(input-section-symbols-probe PRIVATE DMFXLayout
                                                          DMFXCharts
                                                          DMFXWidgets)

add_executable(summary-launch-probe
               Utils/summary_launch_probe.cpp
               ${CMAKE_SOURCE_DIR}/dmfx_app/tools/CommandLineDriver.cpp)
message(VERBOSE
        "DMFX: adding summary-launch-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${CMAKE_SOURCE_DIR}/dmfx_app/tools;${BITSERY_INCLUDE_DIR}")
target_include_directories(summary-launch-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${CMAKE_SOURCE_DIR}/dmfx_app/tools
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFX: adding summary-launch-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets;text2binarymap-support;DMFXCore;DMFXSupport")
target_link_libraries(summary-launch-probe PRIVATE DMFXLayout DMFXCharts
                                                   DMFXWidgets
                                                   text2binarymap-support
                                                   DMFXCore DMFXSupport)

add_executable(table-size-units-probe
               Utils/table_size_units_probe.cpp)
target_include_directories(table-size-units-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
target_link_libraries(table-size-units-probe PRIVATE DMFXLayout DMFXCharts
                                                     DMFXWidgets)

add_executable(summary-slice-probe
               Utils/summary_slice_probe.cpp)
message(VERBOSE
        "DMFX: adding summary-slice-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(summary-slice-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFX: adding summary-slice-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(summary-slice-probe PRIVATE DMFXLayout DMFXCharts
                                                  DMFXWidgets)

add_executable(relocatable-input-probe
               Utils/relocatable_input_probe.cpp)
target_include_directories(relocatable-input-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
target_link_libraries(relocatable-input-probe PRIVATE DMFXLayout DMFXCharts
                                                   DMFXWidgets)

add_executable(summary-search-probe
               Utils/summary_search_probe.cpp)
message(VERBOSE
        "DMFX: adding summary-search-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(summary-search-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFX: adding summary-search-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(summary-search-probe PRIVATE DMFXLayout DMFXCharts
                                                   DMFXWidgets)

add_executable(view-toolbars-probe
               Utils/view_toolbars_probe.cpp)
message(VERBOSE
        "DMFX: adding view-toolbars-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(view-toolbars-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFX: adding view-toolbars-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(view-toolbars-probe PRIVATE DMFXLayout DMFXCharts
                                                  DMFXWidgets)

add_executable(loading-spinner-probe
               Utils/loading_spinner_probe.cpp)
message(VERBOSE
        "DMFX: adding loading-spinner-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(loading-spinner-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFX: adding loading-spinner-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(loading-spinner-probe PRIVATE DMFXLayout
                                                    DMFXCharts
                                                    DMFXWidgets)

add_executable(segments-view-probe
               Utils/segments_view_probe.cpp)
message(VERBOSE
        "DMFX: adding segments-view-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(segments-view-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFX: adding segments-view-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(segments-view-probe PRIVATE DMFXLayout DMFXCharts
                                                  DMFXWidgets)

add_executable(segment-info-probe
               Utils/segment_info_probe.cpp)
message(VERBOSE
        "DMFX: adding segment-info-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(segment-info-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFX: adding segment-info-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(segment-info-probe PRIVATE DMFXLayout DMFXCharts
                                                 DMFXWidgets)

add_executable(segments-numbered-probe
               Utils/segments_numbered_probe.cpp)
message(VERBOSE
        "DMFX: adding segments-numbered-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(segments-numbered-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFX: adding segments-numbered-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(segments-numbered-probe PRIVATE DMFXLayout DMFXCharts
                                                       DMFXWidgets)

add_executable(segment-mapping-fallback-probe
               Utils/segment_mapping_fallback_probe.cpp)
message(VERBOSE
        "DMFX: adding segment-mapping-fallback-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(segment-mapping-fallback-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFX: adding segment-mapping-fallback-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(segment-mapping-fallback-probe PRIVATE DMFXLayout
                                                              DMFXCharts
                                                              DMFXWidgets)

add_executable(elf-only-segments-probe
               Utils/elf_only_segments_probe.cpp)
message(VERBOSE
        "DMFX: adding elf-only-segments-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(elf-only-segments-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFX: adding elf-only-segments-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(elf-only-segments-probe PRIVATE DMFXLayout DMFXCharts
                                                       DMFXWidgets)

add_executable(dmfx-app-plugin-api-probe
               Utils/dmfx_app_plugin_api_probe.cpp)
message(VERBOSE
        "DMFX: adding dmfx-app-plugin-api-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(dmfx-app-plugin-api-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFX: adding dmfx-app-plugin-api-probe link dependencies: DMFXW;DMFXCharts;DMFXCore")
target_link_libraries(dmfx-app-plugin-api-probe PRIVATE DMFXW DMFXCharts
                                                        DMFXCore)

add_subdirectory(AppPlugin/MyApiTestPlugin)

add_executable(discarded-records-probe Utils/discarded_records_probe.cpp)
target_include_directories(discarded-records-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
target_link_libraries(discarded-records-probe PRIVATE DMFXWidgets DMFXCharts)

set(DMFX_GTEST_TARGETS
    discarded-records-probe
    output-section-diff-probe
    elf-diff-probe
    view-help-probe
    memory-report-data-probe
    gui-optimizations-probe
    text-map-to-binary-converter-test gnu-map-to-binary-converter-test
    archive-reader-test logger-probe dmfx-shutdown-probe mapdata-api-probe
    size-summary-pie-chart-probe input-analysis-tree-probe symbols-view-probe
    linker-script-file-view-probe maptableview-columns-probe
    copy-on-right-click-probe empty-view-notice-probe capture-scratchpad-probe
    output-section-symbols-probe rules-view-probe input-section-symbols-probe
    summary-launch-probe table-size-units-probe summary-slice-probe
    relocatable-input-probe summary-search-probe view-toolbars-probe
    loading-spinner-probe segments-view-probe segment-info-probe
    segments-numbered-probe segment-mapping-fallback-probe
    elf-only-segments-probe dmfx-app-plugin-api-probe)
foreach(test_target IN LISTS DMFX_GTEST_TARGETS)
  if(test_target STREQUAL "logger-probe")
    target_link_libraries(${test_target} PRIVATE dmfx-qt-test-main)
  elseif(test_target MATCHES
         "^(text-map-to-binary-converter-test|gnu-map-to-binary-converter-test|archive-reader-test|dmfx-shutdown-probe)$")
    target_link_libraries(${test_target} PRIVATE dmfx-test-main)
  else()
    target_link_libraries(${test_target} PRIVATE dmfx-gui-test-main)
  endif()
endforeach()

set(DMFX_TEST_DEPENDENCIES DMFXPlugin DMFXPy dmfx dmfx-query text2binarymap
                                discarded-records-probe
                                output-section-diff-probe
                                elf-diff-probe
                                view-help-probe
                                memory-report-data-probe
                                gui-performance-probe
                                gui-optimizations-probe
                                text-map-to-binary-converter-test gnu-map-to-binary-converter-test
                                archive-reader-test logger-probe dmfx-shutdown-probe
                                html-dashboard-data-probe
                                mapdata-api-probe size-summary-pie-chart-probe
                                input-analysis-tree-probe symbols-view-probe
                                linker-script-file-view-probe
                                maptableview-columns-probe
                                copy-on-right-click-probe
                                capture-scratchpad-probe
                                output-section-symbols-probe
                                rules-view-probe
                                input-section-symbols-probe
                                summary-launch-probe table-size-units-probe
                                summary-slice-probe
                                relocatable-input-probe
                                summary-search-probe
                                view-toolbars-probe
                                loading-spinner-probe
                                segments-view-probe
                                segment-info-probe
                                segments-numbered-probe
                                segment-mapping-fallback-probe
                                elf-only-segments-probe
                                dmfx-app-plugin-api-probe
                                my-api-test-plugin
                                FileCheck)
set(PYTHON "${Python3_EXECUTABLE}")

set(LIT_COMMAND
    "${PYTHON};${CMAKE_CURRENT_BINARY_DIR}/dmfx-lit.py;${CMAKE_CURRENT_BINARY_DIR};-v;-j8;--output;${CMAKE_CURRENT_BINARY_DIR}/lit-results.json")

add_custom_target(
  check-dmfx
  COMMAND ${LIT_COMMAND}
  COMMENT "Running DMFX lit tests")

add_custom_target(
  dmfx-coverage-report
  COMMAND ${PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/Utils/coverage_report.py
          --source-root ${CMAKE_SOURCE_DIR}
  COMMENT "Printing DMFX test coverage summary")

if(DMFX_ENABLE_LLVM_COV)
  add_custom_target(
    dmfx-llvm-cov
    COMMAND
      ${PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/Utils/llvm_cov_report.py
      --build-root ${CMAKE_BINARY_DIR} --source-root ${CMAKE_SOURCE_DIR}
      --lit-script ${CMAKE_CURRENT_BINARY_DIR}/dmfx-lit.py
      --llvm-profdata ${LLVM_PROFDATA_EXECUTABLE} --llvm-cov
      ${LLVM_COV_EXECUTABLE} --output-dir
      ${CMAKE_CURRENT_BINARY_DIR}/llvm-cov
    COMMENT "Running DMFX lit tests with llvm-cov instrumentation")

  message(VERBOSE
          "DMFX: adding dmfx-llvm-cov dependencies: ${DMFX_TEST_DEPENDENCIES}")
  add_dependencies(dmfx-llvm-cov ${DMFX_TEST_DEPENDENCIES})
endif()

add_custom_target(
  dmfx-python-cov
  COMMAND ${PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/Utils/python_cov_report.py
          --build-root ${CMAKE_BINARY_DIR} --source-root ${CMAKE_SOURCE_DIR}
          --lit-script ${CMAKE_CURRENT_BINARY_DIR}/dmfx-lit.py --output-dir
          ${CMAKE_CURRENT_BINARY_DIR}/python-cov
  COMMENT "Running DMFX lit tests with Python coverage instrumentation")

message(VERBOSE
        "DMFX: adding check-dmfx dependencies: ${DMFX_TEST_DEPENDENCIES}")
add_dependencies(check-dmfx ${DMFX_TEST_DEPENDENCIES})
message(VERBOSE
        "DMFX: adding dmfx-python-cov dependencies: ${DMFX_TEST_DEPENDENCIES}")
add_dependencies(dmfx-python-cov ${DMFX_TEST_DEPENDENCIES})
