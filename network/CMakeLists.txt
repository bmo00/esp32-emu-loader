# Network app of the loader (WiFi transfer), flashed to the esp1 partition. Shares the sources of
# the loader in ../main and its components; built with: idf.py -C network build
cmake_minimum_required(VERSION 3.16)
set(EXTRA_COMPONENT_DIRS ${CMAKE_CURRENT_LIST_DIR}/../components)
set(SDKCONFIG_DEFAULTS "${CMAKE_CURRENT_LIST_DIR}/../sdkconfig.defaults;${CMAKE_CURRENT_LIST_DIR}/sdkconfig.defaults")
file(STRINGS ${CMAKE_CURRENT_LIST_DIR}/../version.txt PROJECT_VER LIMIT_COUNT 1)
# The partition table of the loader without the loader partition: the build checks the size of
# the image against the smallest app partition, and this app goes to esp1. Only used for that.
file(STRINGS ${CMAKE_CURRENT_LIST_DIR}/../partitions.csv table)
list(FILTER table EXCLUDE REGEX "^loader,")
string(REPLACE ";" "\n" table "${table}")
file(WRITE ${CMAKE_CURRENT_LIST_DIR}/build/partitions.csv "${table}\n")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(loader-network)

# FabGL includes Arduino and HTTP client headers without declaring those dependencies
idf_component_get_property(fabgl_lib fabgl COMPONENT_LIB)
foreach(dep arduino esp_http_client)
  idf_component_get_property(dep_lib ${dep} COMPONENT_LIB)
  target_link_libraries(${fabgl_lib} PUBLIC ${dep_lib})
endforeach()
target_include_directories(${fabgl_lib} PUBLIC ${CMAKE_SOURCE_DIR}/../compat)
