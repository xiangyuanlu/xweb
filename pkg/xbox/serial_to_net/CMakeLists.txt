set(TARGET_NAME serial_to_net)
add_library(${TARGET_NAME} STATIC)

target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_sources(${TARGET_NAME} PRIVATE 
    "src/serial_to_net.cpp"
)

target_link_libraries(${TARGET_NAME} PUBLIC shell time log tcp com file)
