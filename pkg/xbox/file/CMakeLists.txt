set(TARGET_NAME file)
add_library(${TARGET_NAME} STATIC)


target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_sources(${TARGET_NAME} PRIVATE 
    "src/file.cpp"
    "src/mmap.cpp"
)

target_link_libraries(${TARGET_NAME} PUBLIC shell log)
