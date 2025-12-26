cmake_minimum_required(VERSION 3.14)
project(test)
add_definitions("-Wall -g -w")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -pthread")

set(THIRDPARTY_PATH ${PROJECT_SOURCE_DIR}/../../../third_party)

include_directories("${THIRDPARTY_PATH}/include/")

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
    message("it is arm")
else()
    link_directories("${THIRDPARTY_PATH}/lib/x86/release")
    message("it is x86")
endif()


#add_subdirectory(../typedef typedef.out)
add_subdirectory(../../string string.out)
add_subdirectory(../../shell shell.out)
add_subdirectory(../../file file.out)
add_subdirectory(../../time time.out)
add_subdirectory(../../json json.out)
add_subdirectory(../../config config.out)
add_subdirectory(../../log log.out)
add_subdirectory(../../transfer transfer.out)
add_subdirectory(../../tty tty.out)
#add_subdirectory(../error error.out)
#add_subdirectory(../mqtt mqtt.out)
#add_subdirectory(../serial serial.out)
#add_subdirectory(../md5 md5.out)
#add_subdirectory(../../tcp tcp.out)
#add_subdirectory(../net net.out)
#add_subdirectory(../shm shm.out)
#add_subdirectory(../udp udp.out)
#add_subdirectory(../tsdb tsdb.out)

set(CMAKE_EXE_LINKER_FLAGS "-no-pie")

set(common_lib file json time shell string config log transfer tty)

add_executable(${PROJECT_NAME} ${execSrc})

target_link_libraries(${PROJECT_NAME} glog PocoFoundation ${common_lib})

