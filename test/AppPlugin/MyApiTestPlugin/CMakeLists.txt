add_library(my-api-test-plugin SHARED MyApiTestPlugin.cpp)
set_target_properties(my-api-test-plugin PROPERTIES
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test"
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test"
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")

target_include_directories(my-api-test-plugin
                           PRIVATE ${CMAKE_SOURCE_DIR}/dmfx_app/include)

target_link_libraries(my-api-test-plugin PRIVATE DMFXW DMFXCharts)
