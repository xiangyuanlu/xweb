set(TARGET_NAME serial)
add_library(${TARGET_NAME} STATIC)

INCLUDE_DIRECTORIES(include)

target_include_directories(${TARGET_NAME} PUBLIC "inc")
target_sources(${TARGET_NAME} PRIVATE 
"src/SerialPort.cpp"
)