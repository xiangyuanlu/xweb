cmake_minimum_required(VERSION 3.11)
project(cmdb_demo)
set(CMAKE_CXX_STANDARD 11)
include_directories("../../../third_party/include")
include_directories("../../")
include_directories("../../../")
include_directories("../../../third_party/include/minizip")
include_directories("../../../third_party/include/zlib")
include_directories("../../../third_party/include/tinyxml2")
include_directories("../../common")

aux_source_directory("." demoSrc)
aux_source_directory("../../xweb_server/cmdb" cmdbSrc)
aux_source_directory("../../../template" templateSrc)
aux_source_directory("../../common" commonSrc)


aux_source_directory("../../../lib/util" utils)
#aux_source_directory("../../../lib/log" logs)

list(APPEND allSrc ${utils})
list(APPEND allSrc ${demoSrc})
#list(APPEND allSrc ${logs})
list(APPEND allSrc ${commonSrc})
list(APPEND allSrc ${cmdbSrc})
list(APPEND allSrc ${templateSrc})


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

target_link_libraries(${PROJECT_NAME} PocoJSON PocoDataSQLite PocoData PocoFoundation minizip tinyxml2 z glog handy pthread dl)

