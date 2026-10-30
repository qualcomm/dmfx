find_program(SPHINX_EXECUTABLE NAMES sphinx-build sphinx-build3)

if(NOT SPHINX_EXECUTABLE)
  message(FATAL_ERROR "DMFX_APP_ENABLE_SPHINX_DOCS requires sphinx-build")
endif()

set(DMFX_DOCS_CONF_DIR ${CMAKE_CURRENT_BINARY_DIR})
set(DMFX_DOCS_BUILD_DIR ${CMAKE_CURRENT_BINARY_DIR}/html)
set(DMFX_DOCS_DOCTREE_DIR ${CMAKE_CURRENT_BINARY_DIR}/_doctrees)

configure_file(conf.py.in ${DMFX_DOCS_CONF_DIR}/conf.py @ONLY)

add_custom_target(
  dmfx-docs
  COMMAND
    ${SPHINX_EXECUTABLE} -b html -c ${DMFX_DOCS_CONF_DIR} -d
    ${DMFX_DOCS_DOCTREE_DIR} -q ${CMAKE_CURRENT_SOURCE_DIR}
    ${DMFX_DOCS_BUILD_DIR}
  COMMENT
    "Generating DMFX Sphinx documentation into ${DMFX_DOCS_BUILD_DIR}"
  VERBATIM)
