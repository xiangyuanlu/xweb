#VERSION=`git for-each-ref --sort=creatordate --format='%(refname)' | grep refs/tags | sed -e 's:refs/tags/::g' | tail -1`

.PHONY: clean

armv5: armv5-build #recover

armv7l: armv7l-build #recover

x86: x86-build #recover

armv5-build: #version
	cd build/armv5; cmake -DCMAKE_TOOLCHAIN_FILE=./toolchain.cmake .; make
	mv build/armv5/libxshm.a ../lib/armv5; cp xshm.h ../include/

armv7l-build: #version
	cd build/armv7l; cmake .; make
	mv build/armv7l/libxshm.a ../lib/armv7l; cp xshm.h ../include/

#x86-build: clean version
x86-build: #version
	cd build/x86; cmake .; make -j8
	mv build/x86/libxshm.a ../lib/x86; cp xshm.h ../include/

clean:
	cd build/armv5; rm -rf CMakeCache.txt Makefile CMakeFiles cmake_install.cmake libxshm.a
	cd build/armv7l; rm -rf CMakeCache.txt Makefile CMakeFiles cmake_install.cmake libxshm.a
	cd build/x86; rm -rf CMakeCache.txt Makefile CMakeFiles cmake_install.cmake lixshm.a
