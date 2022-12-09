
aux_source_directory("./" curSrc)
add_executable("protocol_test" ../${logsrc} ${curSrc} ../board/lib/util/signal_queue.h ../board/lib/util/signal_queue.cpp)
target_link_libraries("protocol_test" handy PocoJSON PocoFoundation glog gtest  pthread)
