include(FetchContent)

FetchContent_Declare(
    poco
    SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/../third_party/src/poco
)

FetchContent_MakeAvailable(poco)