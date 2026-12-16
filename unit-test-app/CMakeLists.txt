cmake_minimum_required(VERSION 3.22)

set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../components")
set(TEST_COMPONENTS tlv_protocol sensor_link)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
if("${IDF_TARGET}" STREQUAL "linux")
    idf_build_set_property(COMPILE_OPTIONS "--coverage" APPEND)
    idf_build_set_property(LINK_OPTIONS "--coverage" APPEND)
endif()
idf_build_set_property(MINIMAL_BUILD ON)
project(tlv-unit-tests)
