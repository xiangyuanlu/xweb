cmake_minimum_required(VERSION 2.6)

aux_source_directory("./" converter)
aux_source_directory("../lib/log" logs)
aux_source_directory("../template" templates)
add_executable("converter_test"  ${converter} ${templates} ${logs})
target_link_libraries("converter_test" PocoFoundation  minizip tinyxml2 z handy miniexcel glog gtest lua pthread)
