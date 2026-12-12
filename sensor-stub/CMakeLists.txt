cmake_minimum_required(VERSION 3.16)

# The TLV component is shared with fan-app, so it lives one level above this
# project and the build has to be told where to look.
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../components")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(sensor-stub)
