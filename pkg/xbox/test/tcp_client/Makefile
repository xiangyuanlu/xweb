
#VERSION=`git for-each-ref --sort=creatordate --format='%(refname)' | grep refs/tags | sed -e 's:refs/tags/::g' | tail -1`

.PHONY: clean

arm: #version
	$(shell if [ ! -d "build-x86" ]; then mkdir build-x86; fi; )
	$(shell if [ ! -d "build-arm" ]; then mkdir build-arm; fi; )
	cd build-arm; cmake -DCMAKE_TOOLCHAIN_FILE=../toolchain.cmake -DBUILD_ARM=ON ..; make -j8
	mv build-arm/tcpClient ./
	#arm-linux-strip test

x86: #version
	$(shell if [ ! -d "build-x86" ]; then mkdir build-x86; fi; )
	$(shell if [ ! -d "build-arm" ]; then mkdir build-arm; fi; )
	cd build-x86; cmake -DBUILD_ARM=OFF ..; make -j8
	mv build-x86/tcpClient ./

version:
	sed -i "/VERSION/d" version.h
	echo 'const string XNORTH_VERSION="@VERSION@";' >> version.h
	sed -i "s/@VERSION@/$(VERSION)/g" version.h

clean:
    $(shell if [ -d "build-x86" ]; then rm -rf build-x86/*; fi; )
    $(shell if [ -d "build-arm" ]; then rm -rf build-arm/*; fi; )

