cmake_minimum_required(VERSION 3.11)
project(producer)
set(CMAKE_CXX_STANDARD 11)

include_directories("../")
include_directories("../")
include_directories("../include")


aux_source_directory("./" testSrc)

list(APPEND allSrc ${testSrc})



foreach(src ${allSrc})
    if (${src} MATCHES "_test")
        continue()
    endif ()
    list(APPEND execSrc ${src})
endforeach()

link_directories("../lib")
add_executable(${PROJECT_NAME} ${execSrc})
message("${PROTOBUF_LIBRARIES}")
target_link_libraries(${PROJECT_NAME} xshm )

