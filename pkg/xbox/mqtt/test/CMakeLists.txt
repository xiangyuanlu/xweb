cmake_minimum_required(VERSION 3.11)
project(mqtt)
set(CMAKE_CXX_STANDARD 11)

include_directories("../include")

aux_source_directory("./" testSrc)
aux_source_directory("../src" mqttSrc)

list(APPEND allSrc ${testSrc})
list(APPEND allSrc ${mqttSrc})

foreach(src ${allSrc})
    if (${src} MATCHES "_test")
        continue()
    endif ()
    list(APPEND execSrc ${src})
endforeach()

#link_directories("../../../lib/arm")
#link_directories("../../../lib/x86")
add_executable(${PROJECT_NAME} ${execSrc})

#target_link_libraries(${PROJECT_NAME} paho-mqtt3a pthread)
target_link_libraries(${PROJECT_NAME} pthread)
