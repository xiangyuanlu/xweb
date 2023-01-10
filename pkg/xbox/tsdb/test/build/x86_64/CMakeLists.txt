cmake_minimum_required(VERSION 3.11)
project(xtsdbTest)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11")
include_directories("../../../include")
include_directories("../third_party/include")

include_directories("../../common")
include_directories("../../common/sqlite")
include_directories("../../common/sqlite/include")
include_directories("../../common/sqlite/sqlite3")

aux_source_directory("../../common" commonSrc)
aux_source_directory("../../common/sqlite" commonSqliteSrc)
aux_source_directory("../../common/sqlite/sqlite3" commonSqliteSqlite3Src)
aux_source_directory("../../common/sqlite/src" commonSqliteSrcSrc)
aux_source_directory("../../" tsdbSrc)

list(APPEND allSrc ${commonSrc})
list(APPEND allSrc ${commonSqliteSrc})
list(APPEND allSrc ${commonSqliteSqlite3Src})
list(APPEND allSrc ${commonSqliteSrcSrc})
list(APPEND allSrc ${tsdbSrc})

foreach(src ${allSrc})
    if (${src} MATCHES "_test")
        continue()
    endif ()
    list(APPEND execSrc ${src})
endforeach()

link_directories( "../../../lib/x86_64/")
add_executable(${PROJECT_NAME} ${execSrc})

target_link_libraries(${PROJECT_NAME} xstd -lpthread zstd dl)

