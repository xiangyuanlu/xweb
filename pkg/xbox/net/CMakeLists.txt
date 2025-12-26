set(TARGET_NAME net)
add_library(${TARGET_NAME} STATIC)

target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_sources(${TARGET_NAME} PRIVATE 
    "src/net_intf.cpp"
    "src/net_service.cpp"
)

target_link_libraries(${TARGET_NAME} PUBLIC typedef string shell file error time)
