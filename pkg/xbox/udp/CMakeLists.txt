set(TARGET_NAME udp)
add_library(${TARGET_NAME})


target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_sources(${TARGET_NAME} PRIVATE 
    "src/udp.cpp"
)