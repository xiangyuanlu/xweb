VERSION=`git for-each-ref --sort=creatordate --format='%(refname)' | grep refs/tags | sed -e 's:refs/tags/::g' | tail -1`

.PHONY: clean

cur_path=$(shell pwd)
xboard_path=$(cur_path)/../../..
board_path=$(xboard_path)/GITLAB_KE_BUILD/board
drivers_path=$(xboard_path)/GITLAB_KE_BUILD/drivers
toolchain_path=$(xboard_path)/GITLAB_KE_BUILD/toolchain

armv5: version armv5-build

x86: version x86-build

armv7l: version armv7l-build

test: x86-test

armv5-build:
	cd build/armv5; cmake -DCMAKE_TOOLCHAIN_FILE=$(toolchain_path)/armv5-toolchain.cmake .; make -j8
	cd build/armv5/lib; arm-linux-strip lib*.so;

armv7l-build:
	cd build/armv7l; cmake -DCMAKE_TOOLCHAIN_FILE=$(toolchain_path)/armv7l-toolchain.cmake .; make -j4
	#cd build/armv7l; cmake .; make -j4

x86-build:
	cd build/x86_64; cmake .; make -j8

x86-test:
	cd build/x86_test; cmake .; make -j8
	cp build/x86_test/parser ./

version:
	`awk '/version/{print}' version.h | awk -F= '{print $$2}' | awk -F\" '{print $$2}' > ver`

clean:
	cd build/armv5; rm -rf CMakeCache.txt CMakeFiles Makefile cmake_install.cmake lib/ *.out
	cd build/x86_64; rm -rf CMakeCache.txt CMakeFiles Makefile cmake_install.cmake lib/ *.out
	cd build/armv7l; rm -rf CMakeCache.txt CMakeFiles Makefile cmake_install.cmake lib/ *.out
	cd build/x86_test; rm -rf CMakeCache.txt CMakeFiles Makefile cmake_install.cmake lib/ *.out
	rm -rf ver

recover:
	git checkout version.h

