set(TARGET_NAME io_passthrough)

add_library(${TARGET_NAME} STATIC)

target_include_directories(${TARGET_NAME} PUBLIC "inc")

target_sources(${TARGET_NAME} PRIVATE 
    "src/io_passthrough.cpp"
    "src/io_to_net.cpp"
)

target_link_libraries(${TARGET_NAME} PUBLIC 
    tcp
    log
    string
    system
    absl::strings
)


