ARG BASE_IMAGE=base
FROM ${BASE_IMAGE}

ARG SDK_ARCHIVE=ci/runner/assets/arm-buildroot-linux-gnueabihf_sdk-buildroot.tar.gz
ARG NODE_ARCHIVE=ci/runner/assets/node-v16.20.2-linux-x64.tar.xz
ARG SDK_DIR=/opt/xweb-tools/arm-buildroot-linux-gnueabihf_sdk-buildroot
ARG NODE_DIR=/opt/xweb-tools/node

ENV PATH="/usr/local/bin:${NODE_DIR}/bin:${PATH}"

COPY ${SDK_ARCHIVE} /tmp/xweb-sdk.tar.gz
COPY ${NODE_ARCHIVE} /tmp/xweb-node.tar.xz
COPY third_party/src/libuuid-1.0.3 /tmp/xweb-third-party/libuuid-1.0.3
COPY third_party/src/zlib /tmp/xweb-third-party/zlib

RUN set -eux; \
    mkdir -p /opt/xweb-tools "${SDK_DIR}" "${NODE_DIR}"; \
    tar -xzf /tmp/xweb-sdk.tar.gz -C /opt/xweb-tools; \
    if [ ! -x "${SDK_DIR}/relocate-sdk.sh" ]; then \
        echo "SDK archive must extract to ${SDK_DIR}" >&2; \
        exit 1; \
    fi; \
    cd "${SDK_DIR}"; \
    ./relocate-sdk.sh; \
    tar -xJf /tmp/xweb-node.tar.xz -C /opt/xweb-tools; \
    node_extract="$(find /opt/xweb-tools -maxdepth 1 -type d -name 'node-v*-linux-x64' | head -n 1)"; \
    test -n "${node_extract}"; \
    rm -rf "${NODE_DIR}"; \
    mv "${node_extract}" "${NODE_DIR}"; \
    ln -sf "${NODE_DIR}/bin/node" /usr/local/bin/node; \
    ln -sf "${NODE_DIR}/bin/npm" /usr/local/bin/npm; \
    npm install -g uglify-js; \
    ln -sf "${NODE_DIR}/bin/uglifyjs" /usr/local/bin/uglifyjs; \
    rm -f /tmp/xweb-sdk.tar.gz /tmp/xweb-node.tar.xz

RUN set -eux; \
    tool="${SDK_DIR}/bin"; \
    for c in \
      arm-linux-gcc arm-linux-g++ arm-linux-strip \
      arm-linux-ar arm-linux-ranlib arm-linux-nm arm-linux-ld arm-linux-objcopy arm-linux-objdump \
      arm-linux-gcc-ar arm-linux-gcc-ranlib arm-linux-gcc-nm; do \
        target="${tool}/${c}"; \
        if [ -x "${target}" ]; then \
          printf '#!/bin/sh\nexec "%s" "$@"\n' "${target}" > "/usr/local/bin/${c}"; \
          chmod 0755 "/usr/local/bin/${c}"; \
        fi; \
    done; \
    for c in gcc g++ strip ar ranlib nm ld objcopy objdump; do \
      target="${tool}/arm-buildroot-linux-gnueabihf-${c}"; \
      if [ -x "${target}" ]; then \
        printf '#!/bin/sh\nexec "%s" "$@"\n' "${target}" > "/usr/local/bin/arm-linux-gnueabihf-${c}"; \
        chmod 0755 "/usr/local/bin/arm-linux-gnueabihf-${c}"; \
      fi; \
    done

RUN set -eux; \
    sysroot="$("${SDK_DIR}/bin/arm-buildroot-linux-gnueabihf-gcc" -print-sysroot)"; \
    src=/tmp/xweb-third-party/libuuid-1.0.3; \
    build=/tmp/xweb-libuuid-build; \
    rm -rf "${build}"; \
    mkdir -p "${build}"; \
    cp -a "${src}/." "${build}/"; \
    cd "${build}"; \
    CC=arm-linux-gnueabihf-gcc AR=arm-linux-gnueabihf-ar RANLIB=arm-linux-gnueabihf-ranlib ./configure --host=arm-buildroot-linux-gnueabihf --prefix=/usr --disable-shared --enable-static; \
    mkdir -p /tmp/xweb-libuuid-obj; \
    objs=""; \
    for s in clear compare copy gen_uuid isnull pack parse unpack unparse uuid_time randutils; do \
      arm-linux-gnueabihf-gcc -DHAVE_CONFIG_H -I"${build}" -fPIC -O2 -c "${build}/${s}.c" -o "/tmp/xweb-libuuid-obj/${s}.o"; \
      objs="${objs} /tmp/xweb-libuuid-obj/${s}.o"; \
    done; \
    arm-linux-gnueabihf-ar qc /tmp/xweb-libuuid-obj/libuuid.a ${objs}; \
    arm-linux-gnueabihf-ranlib /tmp/xweb-libuuid-obj/libuuid.a; \
    mkdir -p "${sysroot}/usr/include/uuid" "${sysroot}/usr/lib/pkgconfig" "${sysroot}/usr/lib"; \
    cp -f "${build}/uuid.h" "${sysroot}/usr/include/uuid/uuid.h"; \
    cp -f "${build}/uuid.h" "${sysroot}/usr/include/uuid.h"; \
    cp -f /tmp/xweb-libuuid-obj/libuuid.a "${sysroot}/usr/lib/libuuid.a"; \
    if [ -f "${build}/uuid.pc" ]; then cp -f "${build}/uuid.pc" "${sysroot}/usr/lib/pkgconfig/uuid.pc"; fi; \
    mkdir -p /usr/include/uuid; \
    cp -f "${build}/uuid.h" /usr/include/uuid/uuid.h; \
    if [ -e /usr/lib64/libuuid.so.1 ] && [ ! -e /usr/lib64/libuuid.so ]; then ln -s libuuid.so.1 /usr/lib64/libuuid.so; fi; \
    rm -rf "${build}" /tmp/xweb-libuuid-obj

RUN set -eux; \
    sysroot="$("${SDK_DIR}/bin/arm-buildroot-linux-gnueabihf-gcc" -print-sysroot)"; \
    src=/tmp/xweb-third-party/zlib; \
    build=/tmp/xweb-zlib-build; \
    rm -rf "${build}"; \
    mkdir -p "${build}"; \
    cp "${src}/zconf.h" "${build}/zconf.h"; \
    objs=""; \
    for s in adler32 compress crc32 deflate gzclose gzlib gzread gzwrite infback inffast inflate inftrees trees uncompr zutil; do \
      arm-linux-gnueabihf-gcc -O2 -fPIC -I"${src}" -I"${build}" -c "${src}/${s}.c" -o "${build}/${s}.o"; \
      objs="${objs} ${build}/${s}.o"; \
    done; \
    arm-linux-gnueabihf-ar qc "${build}/libz.a" ${objs}; \
    arm-linux-gnueabihf-ranlib "${build}/libz.a"; \
    mkdir -p "${sysroot}/usr/lib" "${sysroot}/usr/include"; \
    cp -f "${build}/libz.a" "${sysroot}/usr/lib/libz.a"; \
    cp -f "${src}/zlib.h" "${build}/zconf.h" "${sysroot}/usr/include/"; \
    rm -rf "${build}" /tmp/xweb-third-party

RUN set -eux; \
    for tool in git cmake make arm-linux-gcc arm-linux-g++ arm-linux-strip arm-linux-gnueabihf-gcc arm-linux-gnueabihf-g++ arm-linux-gnueabihf-strip arm-linux-gnueabihf-ar arm-linux-gnueabihf-ranlib node npm uglifyjs; do \
      command -v "${tool}"; \
    done; \
    test -f "$(arm-linux-gnueabihf-gcc -print-sysroot)/usr/include/uuid/uuid.h"; \
    test -f "$(arm-linux-gnueabihf-gcc -print-sysroot)/usr/lib/libuuid.a"; \
    test -f "$(arm-linux-gnueabihf-gcc -print-sysroot)/usr/lib/libz.a"; \
    test -f /usr/include/uuid/uuid.h; \
    { test -e /usr/lib64/libuuid.so || test -e /usr/lib/libuuid.so; }
