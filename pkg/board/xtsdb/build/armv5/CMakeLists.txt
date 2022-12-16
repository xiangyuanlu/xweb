cmake_minimum_required(VERSION 3.11)
project(xtsdb)

set(CMAKE_CXX_STANDARD 11)
#set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11")
#SET(CMAKE_C_COMPILER arm-linux-gcc)
#SET(CMAKE_CXX_COMPILER arm-linux-g++)

set(MODULE_PATH ${PROJECT_SOURCE_DIR}/../..)
set(BOARD_PATH ${MODULE_PATH}/..)
set(THIRDPARTY_PATH ${BOARD_PATH}/../third_party)

include_directories("${BOARD_PATH}")
include_directories("${BOARD_PATH}/lib")
include_directories("${THIRDPARTY_PATH}/include")
include_directories("${MODULE_PATH}/inc")
include_directories("${MODULE_PATH}/common")
include_directories("${MODULE_PATH}/common/json")
include_directories("${MODULE_PATH}/src/")
include_directories("${MODULE_PATH}/src/config")
include_directories("${MODULE_PATH}/src/file_opt")

aux_source_directory("${BOARD_PATH}/lib/log" logSrc)
aux_source_directory("${MODULE_PATH}/common" comSrc)
aux_source_directory("${MODULE_PATH}/common/json" jsonSrc)
aux_source_directory("${MODULE_PATH}/src" tsdbSrc)
aux_source_directory("${MODULE_PATH}/src/config" configSrc)
aux_source_directory("${MODULE_PATH}/src/file_opt" fileOptSrc)

list(APPEND allSrc ${comSrc})
list(APPEND allSrc ${jsonSrc})
list(APPEND allSrc ${configSrc})
list(APPEND allSrc ${spotSrc})
list(APPEND allSrc ${fileOptSrc})
list(APPEND allSrc ${tsdbSrc})
list(APPEND allSrc ${logSrc})

foreach(src ${allSrc})
    if (${src} MATCHES "_test")
        continue()
    endif ()
    list(APPEND libSrc ${src})
endforeach()


set(LIBRARY_OUTPUT_PATH ${PROJECT_SOURCE_DIR})

add_library(${PROJECT_NAME} SHARED ${libSrc})
add_library(${PROJECT_NAME}_static STATIC ${libSrc})

set_target_properties(${PROJECT_NAME}_static PROPERTIES OUTPUT_NAME "xtsdb")
set_target_properties(${PROJECT_NAME} PROPERTIES CLEAN_DIRECT_OUTPUT 1)
set_target_properties(${PROJECT_NAME}_static PROPERTIES CLEAN_DIRECT_OUTPUT 1)
set_target_properties(${PROJECT_NAME} PROPERTIES VERSION 1 SOVERSION 1)

link_directories( ${PROJECT_SOURCE_DIR}/lib/arm/ ${THIRDPARTY_PATH}/lib/armv5/release)
target_link_libraries(${PROJECT_NAME}_static zstd glog PocoFoundation)

