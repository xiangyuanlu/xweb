set(TARGET_NAME shm)
add_library(${TARGET_NAME} STATIC)

target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_sources(${TARGET_NAME} PRIVATE
    "src/shm_implement.cc"
    "src/xudp.cc"
    "src/xshm.cc"
)

target_link_libraries(${TARGET_NAME} PUBLIC log string)
