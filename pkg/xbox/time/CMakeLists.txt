set(TARGET_NAME time)
add_library(${TARGET_NAME} STATIC)


target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_sources(${TARGET_NAME} PRIVATE
    "src/time.cpp"
)

target_link_libraries(${TARGET_NAME} PUBLIC json file string log)
