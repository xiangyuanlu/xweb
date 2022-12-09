#toolchain cmake file
SET(CMAKE_SYSTEM_NAME Linux)
#SET(TOOLCHAIN_DIR "/usr/local/arm-linux-uclibc-4.8.5-B02/usr")
SET(TOOLCHAIN_DIR "/usr/local/nuc970-xbro")
SET(3RDPART_LIBS_DIR "thirdpart_dir")
SET(CMAKE_SYSTEM_PROCESSOR "arm")

#specify the cross compiler
#SET(CMAKE_C_COMPILER ${TOOLCHAIN_DIR}/bin/arm-linux-gcc CACHE FILEPATH "Archiver")
#SET(CMAKE_CXX_COMPILER ${TOOLCHAIN_DIR}/bin/arm-linux-g++ CACHE FILEPATH "Archiver")
SET(CMAKE_C_COMPILER ${TOOLCHAIN_DIR}/bin/arm-xbrother-linux-gnueabi-gcc CACHE FILEPATH "Archiver")
SET(CMAKE_CXX_COMPILER ${TOOLCHAIN_DIR}/bin/arm-xbrother-linux-gnueabi-g++ CACHE FILEPATH "Archiver")

#using 4.8.5 compilor
#SET(CMAKE_AR ${TOOLCHAIN_DIR}/bin/arm-linux-ar CACHE FILEPATH "Archiver")
#SET(CMAKE_AS ${TOOLCHAIN_DIR}/bin/arm-linux-as CACHE FILEPATH "Archiver")
#SET(CMAKE_LD  ${TOOLCHAIN_DIR}/bin/arm-linux-ld CACHE FILEPATH "Archiver")
#SET(CMAKE_NM ${TOOLCHAIN_DIR}/bin/arm-linux-nm CACHE FILEPATH "Archiver")
#SET(CMAKE_STRIP  ${TOOLCHAIN_DIR}/bin/arm-linux-strip CACHE FILEPATH "Archiver")

#using 7.4.0 compilor
SET(CMAKE_AR ${TOOLCHAIN_DIR}/bin/arm-xbrother-linux-gnueabi-ar CACHE FILEPATH "Archiver")
SET(CMAKE_AS ${TOOLCHAIN_DIR}/bin/arm-xbrother-linux-gnueabi-as CACHE FILEPATH "Archiver")
SET(CMAKE_LD  ${TOOLCHAIN_DIR}/bin/arm-xbrother-linux-gnueabi-ld CACHE FILEPATH "Archiver")
SET(CMAKE_NM ${TOOLCHAIN_DIR}/bin/arm-xbrother-linux-gnueabi-nm CACHE FILEPATH "Archiver")
SET(CMAKE_STRIP  ${TOOLCHAIN_DIR}/bin/arm-xbrother-linux-gnueabi-strip CACHE FILEPATH "Archiver")


# where is the target environment
SET(CMAKE_FIND_ROOT_PATH  ${TOOLCHAIN_DIR} ${3RDPART_LIBS_DIR})

# search for programs in the build host directories
SET(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)

# for libraries and headers in the target directories
SET(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
SET(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
