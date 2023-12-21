set(TARGET_NAME shell)
add_library(${TARGET_NAME}  STATIC)

target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_sources(${TARGET_NAME} PRIVATE 
    "src/shell.cpp"
)

target_link_libraries(${TARGET_NAME} PUBLIC log string)
