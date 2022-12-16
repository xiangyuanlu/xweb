include(FetchContent)
FetchContent_Declare(
    glog
    SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/../third_party/src/glog
)

FetchContent_MakeAvailable(glog)