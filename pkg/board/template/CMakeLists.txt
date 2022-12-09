cmake_minimum_required(VERSION 3.11)
project(template)

set(MODULE_PATH ${PROJECT_SOURCE_DIR})
set(THIRDPARTY_PATH ${MODULE_PATH}/../../third_party)
set(BOARD_PATH ${MODULE_PATH}/../../board)

include_directories("${THIRDPARTY_PATH}/include")
include_directories("${BOARD_PATH}")

aux_source_directory("./" curSrc)
aux_source_directory("../lib/util" utils)
aux_source_directory("../lib/log" logs)

link_directories("${THIRDPARTY_PATH}/lib/x86/release" "${BOARD_PATH}/xlib/lib/x86")

add_executable("template" ${utils} ${logs} ${curSrc})
target_link_libraries("template" handy PocoJSON PocoFoundation  minizip tinyxml2 z  glog gtest  pthread)
