set(TARGET_NAME system)
add_library(${TARGET_NAME} STATIC)

target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_sources(${TARGET_NAME} PRIVATE 
    "src/system.cpp"
)

target_link_libraries(${TARGET_NAME} PUBLIC shell file)
