set(TARGET_NAME compress)
add_library(${TARGET_NAME})


target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_sources(${TARGET_NAME} PRIVATE 
    "src/gz.cpp"
)