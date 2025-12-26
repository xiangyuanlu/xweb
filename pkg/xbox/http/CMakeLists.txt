set(TARGET_NAME http)
add_library(${TARGET_NAME} STATIC)

set(THIRDPARTY_PATH ${PROJECT_SOURCE_DIR}/../../third_party)
include_directories("${THIRDPARTY_PATH}/include/")

target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_sources(${TARGET_NAME} PRIVATE 
    "src/multipart_parser.cpp"
)
target_link_libraries(${TARGET_NAME} PUBLIC string log)
