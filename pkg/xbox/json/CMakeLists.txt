set(TARGET_NAME json)
add_library(${TARGET_NAME} STATIC)


target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_sources(${TARGET_NAME} PRIVATE 
    "src/cJSON.c"
    "src/CJsonObject.cpp"
)

target_link_libraries(${TARGET_NAME} PUBLIC file)
