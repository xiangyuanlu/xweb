cmake_minimum_required(VERSION 3.14)

set(TARGET_NAME test)
project(test)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -pthread")

set(THIRDPARTY_PATH ${PROJECT_SOURCE_DIR}/../../../third_party)
set(XBOX_PATH ${PROJECT_SOURCE_DIR}/../../)
set(LIB_PATH ${XBOX_PATH}/lib)
include_directories("${THIRDPARTY_PATH}/include/")
include_directories("./")

aux_source_directory("./" mainSrc)

list(APPEND allSrc ${mainSrc})

foreach(src ${allSrc})
    if (${src} MATCHES "_test")
        continue()
    endif ()
    list(APPEND execSrc ${src})
endforeach()

option(BUILD_ARM "build for arm" OFF)
if (BUILD_ARM)
    link_directories("${THIRDPARTY_PATH}/lib/armv5/release")
    link_directories("${LIB_PATH}/armv5/")
    message("it is arm")
else()
    link_directories("${THIRDPARTY_PATH}/lib/x86/release")
    link_directories("${LIB_PATH}/x86/")
    message("it is x86")
endif()

add_executable(${TARGET_NAME} ${execSrc})

add_subdirectory(../../string string.out)
add_subdirectory(../../shell shell.out)
add_subdirectory(../../file file.out)
add_subdirectory(../../time time.out)
add_subdirectory(../../json json.out)
add_subdirectory(../../log log.out)
add_subdirectory(../../system system.out)
add_subdirectory(../../xl excel-xl.out)

set(CMAKE_EXE_LINKER_FLAGS "-no-pie")

set(common_lib string shell time file json log system excel-xl)

target_link_libraries(${TARGET_NAME} PRIVATE ${common_lib} xlnt)


