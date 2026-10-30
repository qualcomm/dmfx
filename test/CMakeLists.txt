set(TEST_ARGS "")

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

set(DMFXQT_LIT_RUNTIME_PATHS "")
if(WIN32)
  get_filename_component(DMFXQT_LLVM_PACKAGE_ROOT "${LLVM_DIR}/../../.."
                         ABSOLUTE)
  list(APPEND DMFXQT_LIT_RUNTIME_PATHS
       "${CMAKE_BINARY_DIR}/dmfx_app/lib/Plugin"
       "${CMAKE_BINARY_DIR}/dmfx_app/tools"
       "${CMAKE_BINARY_DIR}/dmfx_plugin"
       "${CMAKE_CURRENT_BINARY_DIR}"
       "${DMFX_LLVM_BIN_DIR}"
       "${DMFXQT_LLVM_PACKAGE_ROOT}/bin"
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
               ${CMAKE_SOURCE_DIR}/dmfx_app/include/dm/Resources/resources.qrc)
set_target_properties(dmfx-shutdown-probe PROPERTIES AUTORCC ON)
target_link_libraries(dmfx-shutdown-probe PRIVATE dmfx-shutdown-entry)

add_executable(html-dashboard-data-probe Utils/html_dashboard_data_probe.cpp)
target_include_directories(html-dashboard-data-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
target_link_libraries(html-dashboard-data-probe PRIVATE DMFXLayout DMFXCharts)

add_executable(mapdata-api-probe Utils/mapdata_api_probe.cpp)
message(VERBOSE
        "DMFXQT: adding mapdata-api-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(mapdata-api-probe PRIVATE
                           ${CMAKE_SOURCE_DIR}/dmfx_app/include
                           ${BITSERY_INCLUDE_DIR})
message(VERBOSE "DMFXQT: adding mapdata-api-probe link dependencies: DMFXCore")
target_link_libraries(mapdata-api-probe PRIVATE DMFXCore)

add_executable(size-summary-pie-chart-probe
               Utils/size_summary_pie_chart_probe.cpp)
message(VERBOSE
        "DMFXQT: adding size-summary-pie-chart-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(size-summary-pie-chart-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFXQT: adding size-summary-pie-chart-probe link dependencies: DMFXCharts")
target_link_libraries(size-summary-pie-chart-probe PRIVATE DMFXCharts)

add_executable(input-analysis-tree-probe
               Utils/input_analysis_tree_probe.cpp)
message(VERBOSE
        "DMFXQT: adding input-analysis-tree-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(input-analysis-tree-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFXQT: adding input-analysis-tree-probe link dependencies: DMFXLayout;DMFXCharts;DMFXLayout")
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

add_executable(capture-scratchpad-probe
               Utils/capture_scratchpad_probe.cpp)
target_include_directories(capture-scratchpad-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
target_link_libraries(capture-scratchpad-probe PRIVATE DMFXLayout DMFXSupport)

add_executable(symbols-view-probe Utils/symbols_view_probe.cpp)
message(VERBOSE
        "DMFXQT: adding symbols-view-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(symbols-view-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFXQT: adding symbols-view-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(symbols-view-probe PRIVATE DMFXLayout DMFXCharts
                                                  DMFXWidgets)

add_executable(output-section-symbols-probe
               Utils/output_section_symbols_probe.cpp)
message(VERBOSE
        "DMFXQT: adding output-section-symbols-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(output-section-symbols-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFXQT: adding output-section-symbols-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(output-section-symbols-probe PRIVATE DMFXLayout
                                                           DMFXCharts
                                                           DMFXWidgets)

add_executable(rules-view-probe
               Utils/rules_view_probe.cpp)
message(VERBOSE
        "DMFXQT: adding rules-view-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(rules-view-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFXQT: adding rules-view-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(rules-view-probe PRIVATE DMFXLayout
                                               DMFXCharts
                                               DMFXWidgets)

add_executable(input-section-symbols-probe
               Utils/input_section_symbols_probe.cpp)
message(VERBOSE
        "DMFXQT: adding input-section-symbols-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(input-section-symbols-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFXQT: adding input-section-symbols-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(input-section-symbols-probe PRIVATE DMFXLayout
                                                          DMFXCharts
                                                          DMFXWidgets)

add_executable(summary-launch-probe
               Utils/summary_launch_probe.cpp
               ${CMAKE_SOURCE_DIR}/dmfx_app/tools/CommandLineDriver.cpp)
message(VERBOSE
        "DMFXQT: adding summary-launch-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${CMAKE_SOURCE_DIR}/dmfx_app/tools;${BITSERY_INCLUDE_DIR}")
target_include_directories(summary-launch-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${CMAKE_SOURCE_DIR}/dmfx_app/tools
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFXQT: adding summary-launch-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets;text2binarymap-support;DMFXCore;DMFXSupport")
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
        "DMFXQT: adding summary-slice-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(summary-slice-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFXQT: adding summary-slice-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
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
        "DMFXQT: adding summary-search-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(summary-search-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFXQT: adding summary-search-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(summary-search-probe PRIVATE DMFXLayout DMFXCharts
                                                   DMFXWidgets)

add_executable(view-toolbars-probe
               Utils/view_toolbars_probe.cpp)
message(VERBOSE
        "DMFXQT: adding view-toolbars-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(view-toolbars-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFXQT: adding view-toolbars-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(view-toolbars-probe PRIVATE DMFXLayout DMFXCharts
                                                  DMFXWidgets)

add_executable(loading-spinner-probe
               Utils/loading_spinner_probe.cpp)
message(VERBOSE
        "DMFXQT: adding loading-spinner-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(loading-spinner-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFXQT: adding loading-spinner-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(loading-spinner-probe PRIVATE DMFXLayout
                                                    DMFXCharts
                                                    DMFXWidgets)

add_executable(segments-view-probe
               Utils/segments_view_probe.cpp)
message(VERBOSE
        "DMFXQT: adding segments-view-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(segments-view-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFXQT: adding segments-view-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(segments-view-probe PRIVATE DMFXLayout DMFXCharts
                                                  DMFXWidgets)

add_executable(segment-info-probe
               Utils/segment_info_probe.cpp)
message(VERBOSE
        "DMFXQT: adding segment-info-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(segment-info-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFXQT: adding segment-info-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(segment-info-probe PRIVATE DMFXLayout DMFXCharts
                                                 DMFXWidgets)

add_executable(segments-numbered-probe
               Utils/segments_numbered_probe.cpp)
message(VERBOSE
        "DMFXQT: adding segments-numbered-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(segments-numbered-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFXQT: adding segments-numbered-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(segments-numbered-probe PRIVATE DMFXLayout DMFXCharts
                                                       DMFXWidgets)

add_executable(segment-mapping-fallback-probe
               Utils/segment_mapping_fallback_probe.cpp)
message(VERBOSE
        "DMFXQT: adding segment-mapping-fallback-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(segment-mapping-fallback-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFXQT: adding segment-mapping-fallback-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(segment-mapping-fallback-probe PRIVATE DMFXLayout
                                                              DMFXCharts
                                                              DMFXWidgets)

add_executable(elf-only-segments-probe
               Utils/elf_only_segments_probe.cpp)
message(VERBOSE
        "DMFXQT: adding elf-only-segments-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(elf-only-segments-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFXQT: adding elf-only-segments-probe link dependencies: DMFXLayout;DMFXCharts;DMFXWidgets")
target_link_libraries(elf-only-segments-probe PRIVATE DMFXLayout DMFXCharts
                                                       DMFXWidgets)

add_executable(dmfx-app-plugin-api-probe
               Utils/dmfx_app_plugin_api_probe.cpp)
message(VERBOSE
        "DMFXQT: adding dmfx-app-plugin-api-probe include directories: ${CMAKE_SOURCE_DIR}/dmfx_app/include;${BITSERY_INCLUDE_DIR}")
target_include_directories(dmfx-app-plugin-api-probe
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include
                                   ${BITSERY_INCLUDE_DIR})
message(VERBOSE
        "DMFXQT: adding dmfx-app-plugin-api-probe link dependencies: DMFXW;DMFXCharts;DMFXCore")
target_link_libraries(dmfx-app-plugin-api-probe PRIVATE DMFXW DMFXCharts
                                                        DMFXCore)

add_subdirectory(AppPlugin/MyApiTestPlugin)

set(DMFXQT_TEST_DEPENDENCIES DMFXPlugin DMFXPy dmfx dmfx-query text2binarymap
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
set(DMFXQT_COVERAGE_REPORT_DEPENDENCIES check-dmfx)

if(WIN32)
  set(PYTHON "python")
else()
  set(PYTHON "python3")
endif()

set(LIT_COMMAND
    "${PYTHON};${CMAKE_CURRENT_BINARY_DIR}/dmfx-lit.py;${CMAKE_CURRENT_BINARY_DIR};-a;-j4")

add_custom_target(
  check-dmfx
  COMMAND ${LIT_COMMAND}
  COMMENT "Running DMFXQT lit tests")

add_custom_target(
  dmfx-coverage-report
  COMMAND ${PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/Utils/coverage_report.py
          --source-root ${CMAKE_SOURCE_DIR}
  COMMENT "Printing DMFXQT test coverage summary")

if(DMFXQT_ENABLE_LLVM_COV)
  add_custom_target(
    dmfx-llvm-cov
    COMMAND
      ${PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/Utils/llvm_cov_report.py
      --build-root ${CMAKE_BINARY_DIR} --source-root ${CMAKE_SOURCE_DIR}
      --lit-script ${CMAKE_CURRENT_BINARY_DIR}/dmfx-lit.py
      --llvm-profdata ${LLVM_PROFDATA_EXECUTABLE} --llvm-cov
      ${LLVM_COV_EXECUTABLE} --output-dir
      ${CMAKE_CURRENT_BINARY_DIR}/llvm-cov
    COMMENT "Running DMFXQT lit tests with llvm-cov instrumentation")

  message(VERBOSE
          "DMFXQT: adding dmfx-llvm-cov dependencies: ${DMFXQT_TEST_DEPENDENCIES}")
  add_dependencies(dmfx-llvm-cov ${DMFXQT_TEST_DEPENDENCIES})
endif()

add_custom_target(
  dmfx-python-cov
  COMMAND ${PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/Utils/python_cov_report.py
          --build-root ${CMAKE_BINARY_DIR} --source-root ${CMAKE_SOURCE_DIR}
          --lit-script ${CMAKE_CURRENT_BINARY_DIR}/dmfx-lit.py --output-dir
          ${CMAKE_CURRENT_BINARY_DIR}/python-cov
  COMMENT "Running DMFXQT lit tests with Python coverage instrumentation")

message(VERBOSE
        "DMFXQT: adding check-dmfx dependencies: ${DMFXQT_TEST_DEPENDENCIES}")
add_dependencies(check-dmfx ${DMFXQT_TEST_DEPENDENCIES})
message(VERBOSE
        "DMFXQT: adding dmfx-coverage-report dependencies: ${DMFXQT_COVERAGE_REPORT_DEPENDENCIES}")
add_dependencies(dmfx-coverage-report ${DMFXQT_COVERAGE_REPORT_DEPENDENCIES})
message(VERBOSE
        "DMFXQT: adding dmfx-python-cov dependencies: ${DMFXQT_TEST_DEPENDENCIES}")
add_dependencies(dmfx-python-cov ${DMFXQT_TEST_DEPENDENCIES})
