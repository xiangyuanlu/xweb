set(TARGET_NAME config)
add_library(${TARGET_NAME} STATIC)

target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_sources(${TARGET_NAME} PRIVATE 
    "src/json_config.cpp"
)

target_link_libraries(${TARGET_NAME} PUBLIC json string log)
