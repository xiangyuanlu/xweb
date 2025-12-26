set(TARGET_NAME sqlite)
add_library(${TARGET_NAME} STATIC)


target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_sources(${TARGET_NAME} PRIVATE 
    "src/sqlite.cpp"
)