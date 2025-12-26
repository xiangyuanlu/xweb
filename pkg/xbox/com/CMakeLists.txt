set(TARGET_NAME com)
add_library(${TARGET_NAME} STATIC)

target_include_directories(${TARGET_NAME} PUBLIC "inc" "src")
target_sources(${TARGET_NAME} PRIVATE
    "src/com.cpp"
    "src/WzSerialPort.cpp"
)

target_link_libraries(${TARGET_NAME} PUBLIC log string json)
