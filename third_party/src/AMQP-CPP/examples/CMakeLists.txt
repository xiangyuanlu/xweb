

###################################
# Boost
###################################

#add_executable(amqpcpp_boost_example libboostasio.cpp)

#add_dependencies(amqpcpp_boost_example amqpcpp)

#target_link_libraries(amqpcpp_boost_example amqpcpp boost_system pthread dl ssl)

###################################
# Libev
###################################

#link_directories("/root/cjc/lib")
#add_executable(amqpcpp_libev_example libevent.cpp)

#add_dependencies(amqpcpp_libev_example amqpcpp)

#target_link_libraries(amqpcpp_libev_example amqpcpp event pthread dl ssl)


###################################
# Libuv
###################################

#add_executable(amqpcpp_libuv_example libuv.cpp)

#add_dependencies(amqpcpp_libuv_example amqpcpp)

#target_link_libraries(amqpcpp_libuv_example amqpcpp uv pthread dl ssl)


########################################
#handy
#########################################

link_directories("/root/cjc/lib")
add_executable(amqpcpp_libhandy_example libHandly.cpp)

add_dependencies(amqpcpp_libhandy_example amqpcpp)

target_link_libraries(amqpcpp_libhandy_example amqpcpp handy pthread dl)
