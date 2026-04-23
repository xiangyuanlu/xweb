# Install script for directory: /home/xbrother/project_cloud2/au02/xweb/third_party/src/handy

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "/usr/local")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "Debug")
  endif()
  message(STATUS "Install configuration: \"${CMAKE_INSTALL_CONFIG_NAME}\"")
endif()

# Set the component getting installed.
if(NOT CMAKE_INSTALL_COMPONENT)
  if(COMPONENT)
    message(STATUS "Install component: \"${COMPONENT}\"")
    set(CMAKE_INSTALL_COMPONENT "${COMPONENT}")
  else()
    set(CMAKE_INSTALL_COMPONENT)
  endif()
endif()

# Install shared libraries without execute permission?
if(NOT DEFINED CMAKE_INSTALL_SO_NO_EXE)
  set(CMAKE_INSTALL_SO_NO_EXE "1")
endif()

# Is this installation the result of a crosscompile?
if(NOT DEFINED CMAKE_CROSSCOMPILING)
  set(CMAKE_CROSSCOMPILING "FALSE")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE STATIC_LIBRARY FILES "/home/xbrother/project_cloud2/au02/xweb/build_debug/_deps/handy-build/libhandy_s.a")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include/handy" TYPE FILE FILES
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/codec.h"
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/conf.h"
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/conn.h"
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/daemon.h"
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/event_base.h"
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/file.h"
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/handy.h"
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/handy-imp.h"
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/http.h"
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/logging.h"
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/net.h"
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/poller.h"
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/port_posix.h"
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/slice.h"
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/stat-svr.h"
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/status.h"
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/threads.h"
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/udp.h"
    "/home/xbrother/project_cloud2/au02/xweb/third_party/src/handy/handy/util.h"
    )
endif()

