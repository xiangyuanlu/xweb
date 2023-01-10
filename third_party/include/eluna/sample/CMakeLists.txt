cmake_minimum_required(VERSION 3.11)
project(eluna)

set(CMAKE_CXX_STANDARD 11)
include_directories("../eluna")
include_directories("./")

aux_source_directory("./" src)
link_directories("/usr/lib64")


add_executable( test ${src})
target_link_libraries("test" lua)
