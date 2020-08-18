cmake_minimum_required(VERSION 3.11)
project(oplog)
set(CMAKE_CXX_STANDARD 11)
include_directories("../../../third_party/include")
include_directories("../../")

aux_source_directory("." oplogSrc)

list(APPEND allSrc ${oplogSrc})

foreach(src ${allSrc})
    if (${src} MATCHES "_test")
        continue()
    endif ()
    list(APPEND execSrc ${src})
endforeach()

link_directories("../../../third_party/lib/x86/release")
add_executable(${PROJECT_NAME} ${execSrc})

#target_link_libraries(${PROJECT_NAME} glog PocoJSON PocoFoundation handy miniexcel
#        paho-mqtt3c-static amqpcpp  grpc++ grpc gpr grpc++_reflection z cares
#        address_sorting protobuf pthread lua dl)

target_link_libraries(${PROJECT_NAME} PocoDataSQLite PocoData PocoFoundation  pthread dl)

