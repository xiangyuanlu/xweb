# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.16.3)

# We name the project and the target for the ExternalProject_Add() call
# to something that will highlight to the user what we are working on if
# something goes wrong and an error message is produced.

project(openssl-populate NONE)

include(ExternalProject)
ExternalProject_Add(openssl-populate
                     "UPDATE_DISCONNECTED" "False"
                    SOURCE_DIR          "/home/xbrother/project_cloud2/au02/xweb/cmake/../third_party/src/openssl-1.1.1k"
                    BINARY_DIR          "/home/xbrother/project_cloud2/au02/xweb/build_debug/_deps/openssl-build"
                    CONFIGURE_COMMAND   ""
                    BUILD_COMMAND       ""
                    INSTALL_COMMAND     ""
                    TEST_COMMAND        ""
                    USES_TERMINAL_DOWNLOAD  YES
                    USES_TERMINAL_UPDATE    YES
)
