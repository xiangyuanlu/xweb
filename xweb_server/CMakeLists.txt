set(TARGET_NAME xweb)

add_compile_options(-fPIC)

set(CMAKE_CXX_STANDARD 17)

set(CMAKE_CXX_FLAGS -pthread)

set(MODULE_PATH ${PROJECT_SOURCE_DIR})
set(BOARD_PATH ${MODULE_PATH}/pkg/board)
set(THIRDPARTY_PATH ${MODULE_PATH}/third_party)
set(XBOX_PATH ${MODULE_PATH}/pkg/xbox)

# 第三方库
include(handy)
include(cinatra)
include(asio)
include(abseil)
#include(openssl)

set(libprotobuf protobuf::libprotobuf)

if(DIRECT_LINK_LIB)
    # 在采集器环境中使用静态库
    link_directories(${THIRDPARTY_PATH}/libs/${HARD_PLAT})
    set(libprotobuf protobuf)
else()
    include(minizip)
    include(poco)
    include(protobuf)
    include(tinyxml2)
    include(glog)
endif()

include_directories("${THIRDPARTY_PATH}/include")
include_directories("${THIRDPARTY_PATH}/include/openssl/include")
include_directories("${THIRDPARTY_PATH}/include/grpc/include")
include_directories("${THIRDPARTY_PATH}/include/protobuf")
include_directories("${THIRDPARTY_PATH}/include/minizip")
include_directories("${THIRDPARTY_PATH}/include/zlib")
include_directories("${THIRDPARTY_PATH}/include/tinyxml2")
include_directories("${THIRDPARTY_PATH}/include/protobuf")
include_directories("${BOARD_PATH}/lib/eeprom")
include_directories("${BOARD_PATH}/lib")
include_directories("${MODULE_PATH}")
include_directories("${BOARD_PATH}")
include_directories("${MODULE_PATH}/xweb_server")
include_directories("${MODULE_PATH}/pkg/util/xshm")
include_directories("${MODULE_PATH}/pkg/util/checkfunc")


aux_source_directory("${BOARD_PATH}/template" templateSrc)
aux_source_directory("${BOARD_PATH}/lib/encrypt" encryptSrc)
aux_source_directory("${BOARD_PATH}/lib/eeprom" eepromSrc)
aux_source_directory("${BOARD_PATH}/lib/util" utilSrc)

aux_source_directory("${MODULE_PATH}/pkg/util/xshm" xshmSrc)
aux_source_directory("${MODULE_PATH}/pkg/util/checkfunc" checkfuncSrc)

aux_source_directory("${MODULE_PATH}/xweb_server/cmdb" cmdbSrc)
aux_source_directory("${MODULE_PATH}/xweb_server/auth" authSrc)
aux_source_directory("${MODULE_PATH}/xweb_server/com_io" comioSrc)
aux_source_directory("${MODULE_PATH}/xweb_server/network" networkSrc)
aux_source_directory("${MODULE_PATH}/xweb_server/oplog" oplogSrc)
aux_source_directory("${MODULE_PATH}/xweb_server/configuration" configurationSrc)
aux_source_directory("${MODULE_PATH}/xweb_server/passthrough" passthroughSrc)
aux_source_directory("${MODULE_PATH}/xweb_server/upgrade" upgradeSrc)
aux_source_directory("${MODULE_PATH}/xweb_server" xwebServerSrc)
aux_source_directory("${MODULE_PATH}" xwebSrc)
aux_source_directory("${MODULE_PATH}/proto/bizmod.v1" protoSrc)

list(APPEND allSrc ${encryptSrc})
list(APPEND allSrc ${eepromSrc})
list(APPEND allSrc ${templateSrc})
list(APPEND allSrc ${oplogSrc})
list(APPEND allSrc ${cmdbSrc})
list(APPEND allSrc ${authSrc})
list(APPEND allSrc ${comioSrc})
list(APPEND allSrc ${networkSrc})
list(APPEND allSrc ${passthroughSrc})
list(APPEND allSrc ${upgradeSrc})
list(APPEND allSrc ${configurationSrc})
list(APPEND allSrc ${xwebServerSrc})
list(APPEND allSrc ${xwebSrc})
list(APPEND allSrc ${checkfuncSrc})
list(APPEND allSrc ${utilSrc})
list(APPEND allSrc ${protoSrc})
list(APPEND allSrc ${xshmSrc})

#add xbox modules
add_subdirectory(${XBOX_PATH}/algorithm algorithm.out)
add_subdirectory(${XBOX_PATH}/string string.out)
add_subdirectory(${XBOX_PATH}/system system.out)
add_subdirectory(${XBOX_PATH}/shell shell.out)
add_subdirectory(${XBOX_PATH}/file file.out)
add_subdirectory(${XBOX_PATH}/time time.out)
add_subdirectory(${XBOX_PATH}/json json.out)
add_subdirectory(${XBOX_PATH}/config config.out)
add_subdirectory(${XBOX_PATH}/tcp tcp.out)
add_subdirectory(${XBOX_PATH}/http http.out)
add_subdirectory(${XBOX_PATH}/log log.out)
add_subdirectory(${XBOX_PATH}/tty tty.out)
add_subdirectory(${XBOX_PATH}/transfer transfer.out)
add_subdirectory(${XBOX_PATH}/com com.out)
add_subdirectory(${XBOX_PATH}/serial_to_net serial_to_net.out)

set(common_lib algorithm file json config time shell string tcp system http log transfer tty com serial_to_net)

foreach(src ${allSrc})
    if (${src} MATCHES "_test")
        continue()
    endif ()
    list(APPEND execSrc ${src})
endforeach()

add_executable(${TARGET_NAME} ${execSrc})

add_compile_options(-fstack-protector)

target_link_options(${TARGET_NAME} PUBLIC "LINKER:-disable-new-dtags,--no-as-needed,--dynamic-linker=/opt/data/glusterfsdata/mount/xboard/libsystem_embedded/ld-linux-armhf.so.3,-rpath=/opt/data/glusterfsdata/mount/xboard/libsystem_embedded")

target_link_libraries(${TARGET_NAME}
uuid
ssl
crypto
glog 
PocoDataSQLite
PocoData  
PocoFoundation
minizip
tinyxml2
z
handy_s
dl
pthread
${libprotobuf}
atomic
cinatra
asio
${common_lib}
absl::strings
)

set(EXECUTABLE_OUTPUT_PATH "${CMAKE_CURRENT_LIST_DIR}/../dist")
