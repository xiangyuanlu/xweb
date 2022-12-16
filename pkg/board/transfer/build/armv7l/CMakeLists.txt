cmake_minimum_required(VERSION 3.11)
project(transfer)
set(CMAKE_CXX_STANDARD 11)
set(LIBRARY_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/lib)
add_definitions("-Wall -g -w")
add_compile_options(-fPIC)

set(MODULE_PATH ${PROJECT_SOURCE_DIR}/../..)
set(BOARD_PATH ${MODULE_PATH}/..)
set(THIRDPARTY_PATH ${BOARD_PATH}/../third_party)
set(XBOX_PATH ${BOARD_PATH}/../xbox)

include_directories("${THIRDPARTY_PATH}/include")
include_directories("${BOARD_PATH}")

aux_source_directory("${MODULE_PATH}" allSrc)

foreach(src ${allSrc})
    if (${src} MATCHES "_test")
        continue()
    endif ()
    list(APPEND execSrc ${src})
endforeach()

#add xbox modules
add_subdirectory(${XBOX_PATH}/log log.out)
set(common_lib log)

link_directories("${THIRDPARTY_PATH}/lib/armv7l/release")

add_library(${PROJECT_NAME} SHARED ${execSrc})

target_link_libraries(${PROJECT_NAME} ${common_lib})
