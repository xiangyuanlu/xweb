set(TARGET_NAME timer)
add_library(${TARGET_NAME} STATIC)


target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_sources(${TARGET_NAME} PRIVATE
    "src/timer.cpp"
)

target_link_libraries(${TARGET_NAME} PUBLIC json file string log)
