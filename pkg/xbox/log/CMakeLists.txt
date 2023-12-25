set(TARGET_NAME log)
add_library(${TARGET_NAME} STATIC)

target_include_directories(${TARGET_NAME} PUBLIC "inc")

set(THIRDPARTY_PATH ${PROJECT_SOURCE_DIR}/../../third_party)
include_directories("${THIRDPARTY_PATH}/include/")

target_sources(${TARGET_NAME} PRIVATE
    "src/log.cpp"
)
target_link_libraries("${TARGET_NAME}")

