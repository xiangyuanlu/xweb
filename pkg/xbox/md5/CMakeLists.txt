set(TARGET_NAME md5)
add_library(${TARGET_NAME} STATIC)


target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_sources(${TARGET_NAME} PRIVATE 
    "src/md5.cpp"
    "src/base64.cpp"
)