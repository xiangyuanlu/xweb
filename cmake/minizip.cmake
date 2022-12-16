include(FetchContent)

FetchContent_Declare(
    minizip
    SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/../third_party/src/minizip
)

FetchContent_MakeAvailable(minizip)