# syntax=docker/dockerfile:1.7
# Commit image for HomeKey-ESP32. The firmware itself only builds for ESP32 under ESP-IDF; the fuzz
# targets build the host-portable DigitalDoorKey protocol library (components/DigitalDoorKey) with
# its own host dependencies, which upstream's tests/CMakeLists.txt downloads at configure time.
# Those are pre-fetched here, pinned by sha256, into /opt/toolchains/deps (SPEC §6.2 item 19).
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

USER root
# mbedtls 3.6.6 (upstream tests/CMakeLists.txt pin): static libmbedcrypto, uninstrumented, DWARF 3.
ARG MBEDTLS_VER=3.6.6
ARG MBEDTLS_SHA256=8fb65fae8dcae5840f793c0a334860a411f884cc537ea290ce1c52bb64ca007a
RUN d=/opt/toolchains/deps/mbedtls-${MBEDTLS_VER} && mkdir -p "$d/src" /tmp/dep-build \
 && curl -fsSL -o /tmp/dep.tbz https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-${MBEDTLS_VER}/mbedtls-${MBEDTLS_VER}.tar.bz2 \
 && echo "${MBEDTLS_SHA256}  /tmp/dep.tbz" | sha256sum -c - \
 && tar -xjf /tmp/dep.tbz --strip-components=1 -C "$d/src" \
 && cmake -S "$d/src" -B /tmp/dep-build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_C_FLAGS="-O2 -g -gdwarf-3" -DENABLE_PROGRAMS=OFF -DENABLE_TESTING=OFF \
      -DUSE_SHARED_MBEDTLS_LIBRARY=OFF -DUSE_STATIC_MBEDTLS_LIBRARY=ON -DCMAKE_INSTALL_PREFIX="$d" \
 && cmake --build /tmp/dep-build -j"$(nproc)" && cmake --install /tmp/dep-build \
 && rm -rf /tmp/dep-build /tmp/dep.tbz && chmod -R a+rX "$d"
# libsodium 1.0.20 (upstream tests/CMakeLists.txt pin): static, uninstrumented.
ARG SODIUM_VER=1.0.20
ARG SODIUM_SHA256=ebb65ef6ca439333c2bb41a0c1990587288da07f6c7fd07cb3a18cc18d30ce19
RUN d=/opt/toolchains/deps/libsodium-${SODIUM_VER} && mkdir -p "$d/src" /tmp/dep-build \
 && curl -fsSL -o /tmp/dep.tgz https://download.libsodium.org/libsodium/releases/libsodium-${SODIUM_VER}.tar.gz \
 && echo "${SODIUM_SHA256}  /tmp/dep.tgz" | sha256sum -c - \
 && tar -xzf /tmp/dep.tgz --strip-components=1 -C "$d/src" && cd /tmp/dep-build \
 && "$d/src/configure" --prefix="$d" --enable-static --disable-shared CFLAGS="-O2 -g -gdwarf-3" \
 && make -j"$(nproc)" install \
 && cd / && rm -rf /tmp/dep-build /tmp/dep.tgz && chmod -R a+rX "$d"
# tinycbor v0.6.0 (upstream pin): no CMake build upstream; like upstream's tests/CMakeLists.txt,
# compile every src/*.c into a static lib (uninstrumented, out of tree).
ARG TINYCBOR_VER=0.6.0
ARG TINYCBOR_SHA256=512e2c9fce74f60ef9ed3af59161e905f9e19f30a52e433fc55f39f4c70d27e4
RUN d=/opt/toolchains/deps/tinycbor-${TINYCBOR_VER} && mkdir -p "$d/src" \
 && curl -fsSL -o /tmp/dep.tgz https://github.com/intel/tinycbor/archive/refs/tags/v${TINYCBOR_VER}.tar.gz \
 && echo "${TINYCBOR_SHA256}  /tmp/dep.tgz" | sha256sum -c - \
 && tar -xzf /tmp/dep.tgz --strip-components=1 -C "$d/src" && rm -f /tmp/dep.tgz \
 && mkdir -p "$d/include" "$d/lib" /tmp/dep-build && cd /tmp/dep-build \
 && for f in "$d"/src/src/*.c; do clang -O2 -g -gdwarf-3 -c "$f" -o "$(basename "$f" .c).o" || exit 1; done \
 && ar rcs "$d/lib/libtinycbor.a" ./*.o && cp "$d"/src/src/*.h "$d/include/" \
 && cd / && rm -rf /tmp/dep-build && chmod -R a+rX "$d"
# fmt 12.1.0 (main/CMakeLists.txt pin): headers only, used header-only (FMT_HEADER_ONLY) by the
# pn532_cxx + loggable components the fuzz_pn532 target compiles.
ARG FMT_VER=12.1.0
ARG FMT_SHA256=ea7de4299689e12b6dddd392f9896f08fb0777ac7168897a244a6d6085043fea
RUN d=/opt/toolchains/deps/fmt-${FMT_VER} && mkdir -p "$d/src" \
 && curl -fsSL -o /tmp/dep.tgz https://github.com/fmtlib/fmt/archive/refs/tags/${FMT_VER}.tar.gz \
 && echo "${FMT_SHA256}  /tmp/dep.tgz" | sha256sum -c - \
 && tar -xzf /tmp/dep.tgz --strip-components=1 -C "$d/src" && rm -f /tmp/dep.tgz \
 && cp -r "$d/src/include" "$d/include" && chmod -R a+rX "$d"
# Catch2 v3.7.1 (upstream pin): the test framework of upstream's host test suite.
ARG CATCH2_VER=3.7.1
ARG CATCH2_SHA256=c991b247a1a0d7bb9c39aa35faf0fe9e19764213f28ffba3109388e62ee0269c
RUN d=/opt/toolchains/deps/catch2-${CATCH2_VER} && mkdir -p "$d/src" /tmp/dep-build \
 && curl -fsSL -o /tmp/dep.tgz https://github.com/catchorg/Catch2/archive/refs/tags/v${CATCH2_VER}.tar.gz \
 && echo "${CATCH2_SHA256}  /tmp/dep.tgz" | sha256sum -c - \
 && tar -xzf /tmp/dep.tgz --strip-components=1 -C "$d/src" \
 && cmake -S "$d/src" -B /tmp/dep-build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_STANDARD=20 \
      -DCMAKE_CXX_FLAGS="-O2 -g -gdwarf-3" -DCATCH_INSTALL_DOCS=OFF -DCATCH_INSTALL_EXTRAS=OFF \
      -DBUILD_TESTING=OFF -DCMAKE_INSTALL_PREFIX="$d" \
 && cmake --build /tmp/dep-build -j"$(nproc)" && cmake --install /tmp/dep-build \
 && rm -rf /tmp/dep-build /tmp/dep.tgz && chmod -R a+rX "$d"

# cJSON 1.7.18 (the release ESP-IDF 5.5's json component vendors; main/ConfigManager.cpp parses the
# web UI's config JSON with it): static, uninstrumented, DWARF 3.
ARG CJSON_VER=1.7.18
ARG CJSON_SHA256=3aa806844a03442c00769b83e99970be70fbef03735ff898f4811dd03b9f5ee5
RUN d=/opt/toolchains/deps/cjson-${CJSON_VER} && mkdir -p "$d/src" "$d/include" "$d/lib" /tmp/dep-build \
 && curl -fsSL -o /tmp/dep.tgz https://github.com/DaveGamble/cJSON/archive/refs/tags/v${CJSON_VER}.tar.gz \
 && echo "${CJSON_SHA256}  /tmp/dep.tgz" | sha256sum -c - \
 && tar -xzf /tmp/dep.tgz --strip-components=1 -C "$d/src" && rm -f /tmp/dep.tgz \
 && clang -O2 -g -gdwarf-3 -c "$d/src/cJSON.c" -o /tmp/dep-build/cJSON.o \
 && ar rcs "$d/lib/libcjson.a" /tmp/dep-build/cJSON.o && cp "$d/src/cJSON.h" "$d/include/" \
 && rm -rf /tmp/dep-build && chmod -R a+rX "$d"

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh — repo ships no functional tests"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
