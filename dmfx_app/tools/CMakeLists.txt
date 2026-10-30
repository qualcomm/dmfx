set(CMAKE_AUTORCC ON)

find_package(Qt6 COMPONENTS Core)
find_package(Threads REQUIRED)

add_executable(dmfx
               CommandLineDriver.cpp
               CommandLineDriver.h
               HTMLDashboard.cpp
               HTMLDashboard.h
               HTMLDashboardData.cpp
               HTMLDashboardData.h
               main.cpp
               ${DMFX_RESOURCE_DIR}/resources.qrc)

add_executable(dmfx-query
               dmfx_query.cpp)

add_library(text2binarymap-support STATIC
            text2binarymap.cpp)

add_executable(text2binarymap
               text2binarymap_main.cpp)

target_link_libraries(text2binarymap-support
                      PUBLIC DMFXCore DMFXSupport)

target_link_libraries(dmfx
                      PUBLIC DMFXCore DMFXLayout DMFXCharts
                             DMFXLayout text2binarymap-support DMFXW)
target_link_libraries(dmfx PRIVATE Threads::Threads)
if(WIN32)
  add_custom_command(TARGET dmfx POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:DMFXW>
            $<TARGET_FILE_DIR:dmfx>
    COMMENT "Deploying DMFXW runtime library for dmfx")
endif()

target_link_libraries(dmfx-query
                      PUBLIC DMFXCore DMFXSupport text2binarymap-support)

target_link_libraries(text2binarymap
                      PUBLIC text2binarymap-support)

set(DMFX_APP_RUNTIME_DEPENDENCY_DIRECTORIES)
if(DEFINED ENV{LD_LIBRARY_PATH})
  string(REPLACE ":" ";" DMFX_APP_LD_LIBRARY_PATH_ENTRIES
         "$ENV{LD_LIBRARY_PATH}")
  find_program(DMFX_APP_NM_EXECUTABLE NAMES llvm-nm nm)
  set(DMFX_APP_REQUIRED_LIBCPP_SYMBOL
      "_ZTVNSt3__114basic_ifstreamIcNS_11char_traitsIcEEEE")
  set(DMFX_APP_RUNTIME_DEPENDENCY_DIRECTORIES_PREFERRED)
  set(DMFX_APP_RUNTIME_DEPENDENCY_DIRECTORIES_OTHER)
  foreach(DMFX_APP_RUNTIME_DIR IN LISTS DMFX_APP_LD_LIBRARY_PATH_ENTRIES)
    if(NOT DMFX_APP_RUNTIME_DIR OR NOT IS_DIRECTORY "${DMFX_APP_RUNTIME_DIR}")
      continue()
    endif()

    # Filter out libc++ runtimes that are known to be incompatible with the
    # current DMFX binaries.
    if(DMFX_APP_NM_EXECUTABLE AND EXISTS "${DMFX_APP_RUNTIME_DIR}/libc++.so.1")
      execute_process(
        COMMAND "${DMFX_APP_NM_EXECUTABLE}" -D
                "${DMFX_APP_RUNTIME_DIR}/libc++.so.1"
        OUTPUT_VARIABLE DMFX_APP_LIBCPP_SYMBOLS
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
      if(NOT DMFX_APP_LIBCPP_SYMBOLS MATCHES
             "${DMFX_APP_REQUIRED_LIBCPP_SYMBOL}")
        continue()
      endif()
    endif()

    if(DMFX_APP_RUNTIME_DIR MATCHES "/build_tools/llvm-")
      list(APPEND DMFX_APP_RUNTIME_DEPENDENCY_DIRECTORIES_PREFERRED
           "${DMFX_APP_RUNTIME_DIR}")
    else()
      list(APPEND DMFX_APP_RUNTIME_DEPENDENCY_DIRECTORIES_OTHER
           "${DMFX_APP_RUNTIME_DIR}")
    endif()
  endforeach()
  set(DMFX_APP_RUNTIME_DEPENDENCY_DIRECTORIES
      ${DMFX_APP_RUNTIME_DEPENDENCY_DIRECTORIES_PREFERRED}
      ${DMFX_APP_RUNTIME_DEPENDENCY_DIRECTORIES_OTHER})
  list(REMOVE_DUPLICATES DMFX_APP_RUNTIME_DEPENDENCY_DIRECTORIES)
endif()

if(UNIX AND NOT APPLE)
  set_target_properties(
    dmfx dmfx-query text2binarymap
    PROPERTIES BUILD_RPATH "${DMFX_APP_RUNTIME_DEPENDENCY_DIRECTORIES}"
               INSTALL_RPATH "$ORIGIN/../lib")

  # Emit DT_RPATH so launcher environments with stale LD_LIBRARY_PATH entries
  # (e.g. old libc++ runtimes) do not override the runtime selected at link time.
  target_link_options(dmfx PRIVATE -Wl,--disable-new-dtags)
  target_link_options(dmfx-query PRIVATE -Wl,--disable-new-dtags)
  target_link_options(text2binarymap PRIVATE -Wl,--disable-new-dtags)
endif()

install(TARGETS dmfx dmfx-query text2binarymap
        RUNTIME_DEPENDENCY_SET dmfx_app_runtime_dependencies
        RUNTIME DESTINATION app/bin)

set(DMFX_APP_QT_CORE_LOCATION)
get_target_property(DMFX_APP_QT_CORE_LOCATION Qt6::Core IMPORTED_LOCATION_RELEASE)
if(NOT DMFX_APP_QT_CORE_LOCATION)
  get_target_property(DMFX_APP_QT_CORE_LOCATION Qt6::Core IMPORTED_LOCATION)
endif()
set(DMFX_APP_QT_CORE_DIR)
if(DMFX_APP_QT_CORE_LOCATION)
  get_filename_component(DMFX_APP_QT_CORE_DIR
                         "${DMFX_APP_QT_CORE_LOCATION}" DIRECTORY)
endif()
set(DMFX_APP_QT_LIBRARY_DIR "${DMFX_APP_QT_CORE_DIR}")

if(UNIX AND NOT APPLE)
  set(DMFX_APP_QT_PLUGIN_DIR)
  # Do not leave a build-tree qt.conf next to the executable; this can break
  # local runs by forcing an install-tree plugin layout.
  file(REMOVE "${CMAKE_CURRENT_BINARY_DIR}/qt.conf")

  # Prefer plugin directories colocated with the Qt6::Core runtime that this
  # build actually links against. This avoids mixing plugins from an unrelated
  # host Qt found via qmake/qtpaths.
  foreach(DMFX_APP_QT_PLUGIN_CANDIDATE IN ITEMS
          "${DMFX_APP_QT_CORE_DIR}/../plugins"
          "${DMFX_APP_QT_CORE_DIR}/qt6/plugins")
    if(EXISTS "${DMFX_APP_QT_PLUGIN_CANDIDATE}")
      set(DMFX_APP_QT_PLUGIN_DIR "${DMFX_APP_QT_PLUGIN_CANDIDATE}")
      break()
    endif()
  endforeach()

  find_program(DMFX_APP_QMAKE_EXECUTABLE NAMES qmake6 qmake)
  if(NOT DMFX_APP_QT_PLUGIN_DIR AND DMFX_APP_QMAKE_EXECUTABLE)
    execute_process(
      COMMAND "${DMFX_APP_QMAKE_EXECUTABLE}" -query QT_INSTALL_PLUGINS
      OUTPUT_VARIABLE DMFX_APP_QT_PLUGIN_DIR
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET)
  endif()

  if(NOT DMFX_APP_QT_PLUGIN_DIR)
    find_program(DMFX_APP_QTPATHS_EXECUTABLE NAMES qtpaths6 qtpaths)
    if(DMFX_APP_QTPATHS_EXECUTABLE)
      execute_process(
        COMMAND "${DMFX_APP_QTPATHS_EXECUTABLE}" --query QT_INSTALL_PLUGINS
        OUTPUT_VARIABLE DMFX_APP_QT_PLUGIN_DIR
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
      if(NOT DMFX_APP_QT_LIBRARY_DIR)
        execute_process(
          COMMAND "${DMFX_APP_QTPATHS_EXECUTABLE}" --query QT_INSTALL_LIBS
          OUTPUT_VARIABLE DMFX_APP_QT_LIBRARY_DIR
          OUTPUT_STRIP_TRAILING_WHITESPACE
          ERROR_QUIET)
      endif()
    endif()
  endif()

  if(NOT DMFX_APP_QT_LIBRARY_DIR AND DMFX_APP_QMAKE_EXECUTABLE)
    execute_process(
      COMMAND "${DMFX_APP_QMAKE_EXECUTABLE}" -query QT_INSTALL_LIBS
      OUTPUT_VARIABLE DMFX_APP_QT_LIBRARY_DIR
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET)
  endif()

  set(DMFX_APP_QT_XCB_QPA_LIBRARY)
  if(DMFX_APP_QT_LIBRARY_DIR)
    foreach(DMFX_APP_QT_XCB_QPA_LIBRARY_CANDIDATE IN ITEMS
            "${DMFX_APP_QT_LIBRARY_DIR}/libQt6XcbQpa.so.6"
            "${DMFX_APP_QT_LIBRARY_DIR}/libQt6XcbQpa.so")
      if(EXISTS "${DMFX_APP_QT_XCB_QPA_LIBRARY_CANDIDATE}")
        set(DMFX_APP_QT_XCB_QPA_LIBRARY
            "${DMFX_APP_QT_XCB_QPA_LIBRARY_CANDIDATE}")
        break()
      endif()
    endforeach()
  endif()

  set(DMFX_APP_QT_HAS_XCB_PLATFORM_PLUGIN FALSE)
  if(DMFX_APP_QT_PLUGIN_DIR)
    foreach(DMFX_APP_QT_XCB_PLUGIN_CANDIDATE IN ITEMS
            "${DMFX_APP_QT_PLUGIN_DIR}/platforms/libqxcb.so")
      if(EXISTS "${DMFX_APP_QT_XCB_PLUGIN_CANDIDATE}")
        set(DMFX_APP_QT_HAS_XCB_PLATFORM_PLUGIN TRUE)
        break()
      endif()
    endforeach()
  endif()

  if(DMFX_APP_QT_HAS_XCB_PLATFORM_PLUGIN AND DMFX_APP_QT_XCB_QPA_LIBRARY)
    install(CODE
            "file(INSTALL DESTINATION \"\${CMAKE_INSTALL_PREFIX}/app/lib\" TYPE SHARED_LIBRARY FILES \"${DMFX_APP_QT_XCB_QPA_LIBRARY}\" FOLLOW_SYMLINK_CHAIN)")
  elseif(DMFX_APP_QT_HAS_XCB_PLATFORM_PLUGIN)
    message(WARNING
            "DMFX app install could not locate libQt6XcbQpa. "
            "Qt xcb platform plugin may fail to load from the install tree.")
  endif()

  if(DMFX_APP_QT_PLUGIN_DIR AND EXISTS "${DMFX_APP_QT_PLUGIN_DIR}")
    # Match common Qt deployment layout under app/bin/plugins so any qt.conf
    # that resolves Plugins=plugins relative to the executable keeps working.
    install(DIRECTORY "${DMFX_APP_QT_PLUGIN_DIR}/"
            DESTINATION app/bin/plugins)
    # Keep qt.conf out of the build-tree runtime directory. A qt.conf adjacent
    # to the uninstalled binary can force a non-existent plugin path.
    set(DMFX_APP_QT_CONF_DIR "${CMAKE_CURRENT_BINARY_DIR}/install-support")
    file(MAKE_DIRECTORY "${DMFX_APP_QT_CONF_DIR}")
    set(DMFX_APP_QT_CONF_FILE "${DMFX_APP_QT_CONF_DIR}/qt.conf")
    file(WRITE "${DMFX_APP_QT_CONF_FILE}" "[Paths]\nPlugins = plugins\n")
    install(FILES "${DMFX_APP_QT_CONF_FILE}"
            DESTINATION app/bin)
  else()
    message(WARNING
            "DMFX app install could not determine a Qt plugins directory. "
            "Qt plugin dependencies may be missing from the install tree.")
  endif()
endif()

if(WIN32)
  install(RUNTIME_DEPENDENCY_SET dmfx_app_runtime_dependencies
          DESTINATION app/bin
          DIRECTORIES "${DMFX_APP_QT_CORE_DIR}"
                      "${CMAKE_BINARY_DIR}/dmfx_app/lib/Plugin"
          PRE_EXCLUDE_REGEXES [[api-ms-]] [[ext-ms-]]
          POST_EXCLUDE_REGEXES [[.*[\\/]system32[\\/].*\.dll]])
elseif(UNIX AND NOT APPLE)
  install(RUNTIME_DEPENDENCY_SET dmfx_app_runtime_dependencies
          DESTINATION app/lib
          DIRECTORIES ${DMFX_APP_RUNTIME_DEPENDENCY_DIRECTORIES}
          POST_INCLUDE_REGEXES [[.*/libQt6[^/]*\.so(\.[^/]*)?$]]
                               [[.*/libc\+\+\.so(\.[^/]*)?$]]
                               [[.*/libc\+\+abi\.so(\.[^/]*)?$]]
          POST_EXCLUDE_REGEXES [[^/lib/.*]] [[^/lib64/.*]] [[^/usr/lib/.*]])
endif()
