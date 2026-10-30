if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  cmake_minimum_required(VERSION 3.25)
  project(DMFXDocs LANGUAGES NONE)
endif()

find_program(SPHINX_EXECUTABLE NAMES sphinx-build sphinx-build3)

if(NOT SPHINX_EXECUTABLE)
  message(FATAL_ERROR "DMFX_APP_ENABLE_SPHINX_DOCS requires sphinx-build")
endif()

set(DMFX_DOCS_CONF_DIR ${CMAKE_CURRENT_BINARY_DIR})
set(DMFX_DOCS_BUILD_DIR ${CMAKE_CURRENT_BINARY_DIR}/html)
set(DMFX_DOCS_DOCTREE_DIR ${CMAKE_CURRENT_BINARY_DIR}/_doctrees)
set(DMFX_DOCS_SPHINX_OPTIONS "" CACHE STRING
    "Additional Sphinx arguments for the documentation build")

configure_file(conf.py.in ${DMFX_DOCS_CONF_DIR}/conf.py @ONLY)

add_custom_target(
  dmfx-docs
  COMMAND
    ${SPHINX_EXECUTABLE} ${DMFX_DOCS_SPHINX_OPTIONS} -b html -c
    ${DMFX_DOCS_CONF_DIR} -d
    ${DMFX_DOCS_DOCTREE_DIR} -q ${CMAKE_CURRENT_SOURCE_DIR}
    ${DMFX_DOCS_BUILD_DIR}
  COMMENT
    "Generating DMFX Sphinx documentation into ${DMFX_DOCS_BUILD_DIR}"
  VERBATIM)
