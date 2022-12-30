cmake_minimum_required(VERSION 3.11)
project(parser)
set(CMAKE_CXX_STANDARD 11)
add_definitions("-Wall -g -w")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread")

set(MODULE_PATH ${PROJECT_SOURCE_DIR}/../..)
set(BOARD_PATH ${MODULE_PATH}/..)
set(THIRDPARTY_PATH ${BOARD_PATH}/../third_party)

include_directories("${THIRDPARTY_PATH}/include")
include_directories("${BOARD_PATH}")
include_directories("${BOARD_PATH}/lib")

aux_source_directory("${MODULE_PATH}" parserSrc)
aux_source_directory("${BOARD_PATH}/lib/log" logSrc)
aux_source_directory("${BOARD_PATH}/lib/util" utilSrc)

list(APPEND allSrc ${parserSrc})
list(APPEND allSrc ${logSrc})
list(APPEND allSrc ${utilSrc})

foreach(src ${allSrc})
    list(APPEND execSrc ${src})
endforeach()

link_directories("${THIRDPARTY_PATH}/lib/x86/release")

add_executable(${PROJECT_NAME} ${execSrc})
target_link_libraries(${PROJECT_NAME} glog gtest PocoJSON PocoNet PocoFoundation lua dl)
