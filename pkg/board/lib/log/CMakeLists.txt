cmake_minimum_required(VERSION 2.6)

aux_source_directory("./" log)
add_executable("log_test" ${log})

target_link_libraries("${PROJECT_NAME}" glog gtest handy pthread)
