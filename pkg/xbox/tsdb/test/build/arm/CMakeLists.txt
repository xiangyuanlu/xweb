cmake_minimum_required(VERSION 3.11)


SET(CMAKE_C_COMPILER arm-linux-gcc)
SET(CMAKE_CXX_COMPILER arm-linux-g++)

project(xtsdbTest)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11")

include_directories("../../../include")

aux_source_directory("../../" tsdbSrc)

list(APPEND allSrc ${tsdbSrc})

foreach(src ${allSrc})
    if (${src} MATCHES "_test")
        continue()
    endif ()
    list(APPEND execSrc ${src})
endforeach()

link_directories( "../../../lib/arm/")
add_executable(${PROJECT_NAME} ${execSrc})

target_link_libraries(${PROJECT_NAME} libxstd.a -lpthread zstd)

