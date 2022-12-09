.PHONY: clean

armv5: armv5-build #recover

armv5-build:
	cd build/armv5; cmake -DCMAKE_TOOLCHAIN_FILE=../../../../toolchain/armv5-toolchain.cmake .; make -j8
	cd build/armv5; cp -rf libxtsdb.a ../../../../third_party/lib/armv5/release/

version:
	sed -i "/VERSION/d" version.h
	echo 'const string XNORTH_VERSION="@VERSION@";' >> version.h
	sed -i "s/@VERSION@/$(VERSION)/g" version.h

clean:
	cd build/armv5; rm -rf CMakeCache.txt CMakeFiles Makefile cmake_install.cmake libxtsdb*

recover:
	git checkout version.h
