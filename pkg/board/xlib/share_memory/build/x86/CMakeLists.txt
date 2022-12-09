cmake_minimum_required(VERSION 3.11)
project(xshm)
set(CMAKE_CXX_STANDARD 11)

include_directories("../../")

aux_source_directory("../../" shmSrc)

list(APPEND allSrc ${shmSrc})

foreach(src ${allSrc})
    if (${src} MATCHES "_test")
        continue()
    endif ()
    list(APPEND execSrc ${src})
endforeach()

#ADD_LIBRARY(xshm SHARED ${allSrc})
ADD_LIBRARY(xshm STATIC ${allSrc})

SET_TARGET_PROPERTIES(xshm PROPERTIES CLEAN_DIRECT_OUTPUT 1)

#INSTALL(FILES xshm.h DESTINATION  ${PROJECT_SOURCE_DIR}/../lib/include)
#INSTALL(FILES xshm.h DESTINATION  ${PROJECT_SOURCE_DIR}/include)
#INSTALL(TARGETS xshm LIBRARY DESTINATION ${PROJECT_SOURCE_DIR}/../lib/arm ARCHIVE DESTINATION ${PROJECT_SOURCE_DIR}/../lib/arm)
#INSTALL(TARGETS xshm LIBRARY DESTINATION ${PROJECT_SOURCE_DIR}/lib/ ARCHIVE DESTINATION ${PROJECT_SOURCE_DIR}/lib/)