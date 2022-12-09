
aux_source_directory("../log" logs)
aux_source_directory("." curs)
add_executable("httpServer_test" ${curs} ${logs} ../../publisher/valuePublisher.pb.cc)
target_link_libraries("httpServer_test" glog gtest  protobuf  handy PocoFoundation  pthread)
