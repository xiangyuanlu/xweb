# Install script for directory: /home/xbrother/project_cloud2/au02/xweb/xweb_server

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

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for each subdirectory.
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/_deps/handy-build/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/_deps/cinatra-build/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/_deps/asio-build/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/_deps/abseil-build/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/_deps/openssl-build/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/xweb_server/algorithm.out/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/xweb_server/string.out/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/xweb_server/system.out/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/xweb_server/shell.out/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/xweb_server/file.out/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/xweb_server/time.out/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/xweb_server/json.out/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/xweb_server/config.out/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/xweb_server/tcp.out/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/xweb_server/http.out/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/xweb_server/log.out/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/xweb_server/tty.out/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/xweb_server/transfer.out/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/xweb_server/com.out/cmake_install.cmake")
  include("/home/xbrother/project_cloud2/au02/xweb/build_debug/xweb_server/serial_to_net.out/cmake_install.cmake")

endif()

