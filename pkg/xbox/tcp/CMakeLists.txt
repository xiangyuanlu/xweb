set(TARGET_NAME tcp)
add_library(${TARGET_NAME} STATIC)

target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_sources(${TARGET_NAME} PRIVATE 
    "src/tcp_client.cpp"
    "src/tcp_server.cpp"
)

target_link_libraries(${TARGET_NAME} PUBLIC shell time log string)
