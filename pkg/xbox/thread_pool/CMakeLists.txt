set(TARGET_NAME thread_pool)
add_library(${TARGET_NAME})


target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_sources(${TARGET_NAME} PRIVATE 
    "src/threads.cc"
)