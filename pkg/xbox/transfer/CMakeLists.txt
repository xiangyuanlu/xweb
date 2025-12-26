set(TARGET_NAME transfer)
add_library(${TARGET_NAME} STATIC)

set(THIRDPARTY_PATH ${PROJECT_SOURCE_DIR}/../../third_party)
include_directories("${THIRDPARTY_PATH}/include/")

target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_include_directories(${TARGET_NAME} PUBLIC "src")
target_sources(${TARGET_NAME} PRIVATE
    "src/com_transfer.cpp"
    "src/tcp_transfer.cc"
    "src/transfer.cc"
    "src/udp_transfer.cc"
    "src/utils.cc"
    "src/WzSerialPort.cpp"
)

target_link_libraries(${TARGET_NAME} PUBLIC log)