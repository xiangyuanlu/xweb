cmake_minimum_required(VERSION 3.11)
project(xweb_project)

SET(CMAKE_CXX_FLAGS_DEBUG "$ENV{CXXFLAGS} -O0 -Wall -ggdb3")
SET(CMAKE_CXX_FLAGS_RELEASE "$ENV{CXXFLAGS} -s -O3 -Wall")

set(CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake;${CMAKE_MODULE_PATH}")

include_directories("/home/xbrother/au02/xweb/third_party/src/handy/ssl/")
include(TargetArch)
target_architecture(output_var)
if(output_var MATCHES "armv5")
    message( "-- this is armv5")
    set(DIRECT_LINK_LIB true)
    add_definitions(-D ARMV5_GLIBC)
elseif(output_var MATCHES "x86_64")
    message( "-- this is x86")
    add_definitions(-D DISABLE_SN)
else()
    message( "CMAKE_CPU_ARCHITECTURES:${output_var}")
endif()

add_subdirectory(xweb_server)
