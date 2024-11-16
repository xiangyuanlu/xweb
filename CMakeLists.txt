cmake_minimum_required(VERSION VERSION 3.16)
project(xweb_project)

SET(CMAKE_CXX_FLAGS_DEBUG "$ENV{CXXFLAGS} -O0 -ggdb3")
SET(CMAKE_CXX_FLAGS_RELEASE "$ENV{CXXFLAGS} -s -O3")

set(CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake;${CMAKE_MODULE_PATH}")

include(TargetArch)
target_architecture(output_var)
if(output_var MATCHES "armv5")
    message("-- this is armv5")
    set(DIRECT_LINK_LIB true)
    add_definitions(-D ARMV5_GLIBC)
    set(HARD_PLAT "arm32")
elseif(output_var MATCHES "armv7")
    message("-- this is armv7")
    set(DIRECT_LINK_LIB true)
    set(HARD_PLAT "arm32-AU-O")
    add_definitions(-D DISABLE_SN)
elseif(output_var MATCHES "arm64")
    message("-- this is arm64")
    set(DIRECT_LINK_LIB true)
    set(HARD_PLAT "arm64")
elseif(output_var MATCHES "x86_64")
    message("-- this is amd64")
    set(DIRECT_LINK_LIB true)
    set(HARD_PLAT "amd64")
    add_definitions(-D DISABLE_SN)
else()
    message("CMAKE_CPU_ARCHITECTURES:${output_var}")
endif()

add_subdirectory(xweb_server)



