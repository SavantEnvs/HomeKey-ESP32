# Host build of components/DigitalDoorKey for fuzzing and for upstream's host test suite.
# Mirrors components/DigitalDoorKey/tests/CMakeLists.txt, but takes its dependencies from the
# prebuilt, pinned copies under /opt/toolchains/deps (the image is air-gapped on re-run) instead
# of FetchContent/ExternalProject, and adds the HomeKey sources the upstream test list leaves out
# (they include three ESP-IDF headers, provided host-side by mayhem/shims).
#   -DDDK_FUZZ=ON   libFuzzer harnesses (CMAKE_*_FLAGS carry the sanitizers)
#   -DDDK_TESTS=ON  upstream's test executables (normal flags)
cmake_minimum_required(VERSION 3.16)
project(ddk_mayhem LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(DDK_FUZZ "build fuzz harnesses" OFF)
option(DDK_TESTS "build upstream host tests" OFF)
set(DEPS /opt/toolchains/deps CACHE PATH "prebuilt dependency root")
set(LIB_FUZZING_ENGINE "-fsanitize=fuzzer" CACHE STRING "")
set(STANDALONE_FUZZ_MAIN "" CACHE FILEPATH "")
set(LSAN_OFF_SRC "${CMAKE_CURRENT_SOURCE_DIR}/lsan_off.cc" CACHE FILEPATH "__lsan_is_turned_off() hook, linked into every fuzz and standalone binary")
set(FUZZ_NO_LINK "" CACHE STRING "coverage instrumentation flag, also needed to link the standalone binaries")

set(DDK_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../components/DigitalDoorKey)

add_library(mbedcrypto STATIC IMPORTED)
set_target_properties(mbedcrypto PROPERTIES
    IMPORTED_LOCATION ${DEPS}/mbedtls-3.6.6/lib/libmbedcrypto.a
    INTERFACE_INCLUDE_DIRECTORIES ${DEPS}/mbedtls-3.6.6/include)
add_library(sodium STATIC IMPORTED)
set_target_properties(sodium PROPERTIES
    IMPORTED_LOCATION ${DEPS}/libsodium-1.0.20/lib/libsodium.a
    INTERFACE_INCLUDE_DIRECTORIES ${DEPS}/libsodium-1.0.20/include)

add_library(tinycbor STATIC IMPORTED)
set_target_properties(tinycbor PROPERTIES
    IMPORTED_LOCATION ${DEPS}/tinycbor-0.6.0/lib/libtinycbor.a
    INTERFACE_INCLUDE_DIRECTORIES ${DEPS}/tinycbor-0.6.0/include)

set(DDK_SOURCES
    # upstream tests/CMakeLists.txt list
    ${DDK_ROOT}/src/session/Session.cpp
    ${DDK_ROOT}/src/transport/ApduCommand.cpp
    ${DDK_ROOT}/src/transport/NfcChannel.cpp
    ${DDK_ROOT}/src/transport/BleMessages.cpp
    ${DDK_ROOT}/src/transport/BleMessageSecurity.cpp
    ${DDK_ROOT}/src/transport/BleTransport.cpp
    ${DDK_ROOT}/src/transport/BleChannel.cpp
    ${DDK_ROOT}/src/crypto/CommonCryptoUtils.cpp
    ${DDK_ROOT}/src/crypto/GcmSecureChannel.cpp
    ${DDK_ROOT}/src/crypto/x963kdf.cpp
    ${DDK_ROOT}/src/aliro/Profile.cpp
    ${DDK_ROOT}/src/aliro/BleProfile.cpp
    ${DDK_ROOT}/src/aliro/BleFlow.cpp
    ${DDK_ROOT}/src/aliro/BleAdvertising.cpp
    ${DDK_ROOT}/src/aliro/AliroKeySchedule.cpp
    ${DDK_ROOT}/src/aliro/AliroSecureContext.cpp
    ${DDK_ROOT}/src/aliro/AliroStepUp.cpp
    ${DDK_ROOT}/src/aliro/ProfileFactory.cpp
    ${DDK_ROOT}/src/auth/AliroFastAuth.cpp
    ${DDK_ROOT}/src/auth/AliroStdAuth.cpp
    ${DDK_ROOT}/src/utils/BerTlv.cpp
    ${DDK_ROOT}/src/utils/CoseSign1.cpp
    ${DDK_ROOT}/src/utils/ndef.cpp
    # HomeKey: the profile the firmware runs on every tap, and the HomeKit control point
    ${DDK_ROOT}/src/homekey/Profile.cpp
    ${DDK_ROOT}/src/homekey/ProfileFactory.cpp
    ${DDK_ROOT}/src/homekey/HomeKeyKeySchedule.cpp
    ${DDK_ROOT}/src/homekey/HomeKeySecureContext.cpp
    ${DDK_ROOT}/src/auth/HKFastAuth.cpp
    ${DDK_ROOT}/src/auth/HKStandardAuth.cpp
    ${DDK_ROOT}/src/auth/AttestationAuth.cpp
    ${DDK_ROOT}/src/crypto/ScbSecureChannel.cpp
    ${DDK_ROOT}/src/crypto/ISO18013SecureContext.cpp
    ${DDK_ROOT}/src/utils/HK_HomeKit.cpp
)
add_library(ddk STATIC ${DDK_SOURCES})
target_include_directories(ddk PUBLIC ${DDK_ROOT}/include ${DDK_ROOT}/include/ddk ${DDK_ROOT}/priv
    ${CMAKE_CURRENT_SOURCE_DIR}/shims)
target_link_libraries(ddk PUBLIC mbedcrypto sodium tinycbor)

if(DDK_FUZZ)
    add_library(lsan_off OBJECT ${LSAN_OFF_SRC})
    if(STANDALONE_FUZZ_MAIN)
        add_library(standalone_main OBJECT ${STANDALONE_FUZZ_MAIN})
        set_source_files_properties(${STANDALONE_FUZZ_MAIN} PROPERTIES LANGUAGE C)
    endif()
    foreach(h fuzz_homekey_nfc fuzz_aliro_nfc fuzz_aliro_ble fuzz_hk_homekit fuzz_cose_sign1 fuzz_ndef)
        add_executable(${h} harnesses/${h}.cpp $<TARGET_OBJECTS:lsan_off>)
        target_link_libraries(${h} PRIVATE ddk)
        target_link_options(${h} PRIVATE ${LIB_FUZZING_ENGINE})
        if(STANDALONE_FUZZ_MAIN)
            add_executable(${h}-standalone harnesses/${h}.cpp $<TARGET_OBJECTS:lsan_off>
                $<TARGET_OBJECTS:standalone_main>)
            target_link_libraries(${h}-standalone PRIVATE ddk)
            target_link_options(${h}-standalone PRIVATE ${FUZZ_NO_LINK})
        endif()
    endforeach()
    # Captive-portal DNS parser, compiled from components/dns_server with host shims.
    set(DNS_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../components/dns_server)
    add_executable(fuzz_dns_server harnesses/fuzz_dns_server.c $<TARGET_OBJECTS:lsan_off>)
    target_include_directories(fuzz_dns_server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/shims/dns ${DNS_ROOT} ${DNS_ROOT}/include)
    target_link_options(fuzz_dns_server PRIVATE ${LIB_FUZZING_ENGINE})
    set_target_properties(fuzz_dns_server PROPERTIES LINKER_LANGUAGE CXX)
    # dns_server.c reads dns_question_t (2-byte aligned, not packed) at whatever offset the name ends,
    # so UBSan's alignment check fires on nearly every query and would hide everything else. Only that
    # check is relaxed, only for this source; ASan and the rest of UBSan stay on and halting.
    set(DNS_COPTS -fno-sanitize=alignment)
    target_compile_options(fuzz_dns_server PRIVATE ${DNS_COPTS})
    if(STANDALONE_FUZZ_MAIN)
        add_executable(fuzz_dns_server-standalone harnesses/fuzz_dns_server.c $<TARGET_OBJECTS:lsan_off>
            $<TARGET_OBJECTS:standalone_main>)
        target_include_directories(fuzz_dns_server-standalone PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/shims/dns ${DNS_ROOT} ${DNS_ROOT}/include)
        target_link_options(fuzz_dns_server-standalone PRIVATE ${FUZZ_NO_LINK})
        set_target_properties(fuzz_dns_server-standalone PROPERTIES LINKER_LANGUAGE CXX)
        target_compile_options(fuzz_dns_server-standalone PRIVATE ${DNS_COPTS})
    endif()

    # PN532 frontend driver + the loggable component it logs through; fmt header-only.
    set(PN532_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/../components/pn532_cxx/src/pn532.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../components/pn532_cxx/src/transaction.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../components/loggable/src/loggable.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../components/loggable/src/loggable_os.cpp)
    add_library(pn532 STATIC ${PN532_SOURCES})
    target_include_directories(pn532 PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/../components/pn532_cxx/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../components/loggable/include
        ${DEPS}/fmt-12.1.0/include)
    target_compile_definitions(pn532 PUBLIC FMT_HEADER_ONLY)
    find_package(Threads REQUIRED)
    target_link_libraries(pn532 PUBLIC Threads::Threads)
    add_executable(fuzz_pn532 harnesses/fuzz_pn532.cpp $<TARGET_OBJECTS:lsan_off>)
    target_link_libraries(fuzz_pn532 PRIVATE pn532)
    target_link_options(fuzz_pn532 PRIVATE ${LIB_FUZZING_ENGINE})
    if(STANDALONE_FUZZ_MAIN)
        add_executable(fuzz_pn532-standalone harnesses/fuzz_pn532.cpp $<TARGET_OBJECTS:lsan_off>
            $<TARGET_OBJECTS:standalone_main>)
        target_link_libraries(fuzz_pn532-standalone PRIVATE pn532)
        target_link_options(fuzz_pn532-standalone PRIVATE ${FUZZ_NO_LINK})
    endif()

    # Firmware ConfigManager (main/ConfigManager.cpp): web-UI config JSON, certificate uploads and
    # the msgpack blobs it reloads from NVS. ESP-IDF/Arduino headers come from mayhem/shims/config
    # (NVS is an in-memory map); cJSON is the pinned upstream release ESP-IDF vendors, msgpack-c is
    # the repo's own submodule (components/msgpack-c), built as the firmware builds it.
    set(MSGPACK_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(MSGPACK_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(MSGPACK_ENABLE_SHARED OFF CACHE BOOL "" FORCE)
    set(MSGPACK_GEN_COVERAGE OFF CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../components/msgpack-c/upstream msgpack-c EXCLUDE_FROM_ALL)
    target_compile_definitions(msgpack-c PUBLIC MSGPACK_ZONE_CHUNK_SIZE=1024)
    add_library(cjson STATIC IMPORTED)
    set_target_properties(cjson PROPERTIES
        IMPORTED_LOCATION ${DEPS}/cjson-1.7.18/lib/libcjson.a
        INTERFACE_INCLUDE_DIRECTORIES ${DEPS}/cjson-1.7.18/include)
    add_library(mbedx509 STATIC IMPORTED)
    set_target_properties(mbedx509 PROPERTIES IMPORTED_LOCATION ${DEPS}/mbedtls-3.6.6/lib/libmbedx509.a)
    add_library(configmgr STATIC
        ${CMAKE_CURRENT_SOURCE_DIR}/../main/ConfigManager.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/shims/config/nvs_shim.cpp)
    target_include_directories(configmgr PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/shims/config ${CMAKE_CURRENT_SOURCE_DIR}/shims
        ${CMAKE_CURRENT_SOURCE_DIR}/../main/include ${DEPS}/fmt-12.1.0/include)
    target_compile_definitions(configmgr PUBLIC FMT_HEADER_ONLY CONFIG_IDF_TARGET_ESP32=1)
    # ConfigManager.cpp uses std::span without including <span> (the ESP-IDF toolchain's headers
    # pull it in transitively); force-include it rather than edit the upstream file.
    target_compile_options(configmgr PRIVATE "SHELL:-include span")
    target_link_libraries(configmgr PUBLIC cjson msgpack-c mbedx509 mbedcrypto)
    add_executable(fuzz_config harnesses/fuzz_config.cpp $<TARGET_OBJECTS:lsan_off>)
    target_link_libraries(fuzz_config PRIVATE configmgr)
    target_link_options(fuzz_config PRIVATE ${LIB_FUZZING_ENGINE})
    if(STANDALONE_FUZZ_MAIN)
        add_executable(fuzz_config-standalone harnesses/fuzz_config.cpp $<TARGET_OBJECTS:lsan_off>
            $<TARGET_OBJECTS:standalone_main>)
        target_link_libraries(fuzz_config-standalone PRIVATE configmgr)
        target_link_options(fuzz_config-standalone PRIVATE ${FUZZ_NO_LINK})
    endif()
endif()

if(DDK_TESTS)
    list(APPEND CMAKE_PREFIX_PATH ${DEPS}/catch2-3.7.1)
    find_package(Catch2 3 REQUIRED)
    set(T ${DDK_ROOT}/tests)
    add_library(aliro_test_harness STATIC
        ${T}/harness/aliro_test_endpoint.cpp ${T}/harness/ble_loopback.cpp ${T}/harness/aliro_ble_device.cpp)
    target_include_directories(aliro_test_harness PUBLIC ${T}/harness)
    target_link_libraries(aliro_test_harness PUBLIC ddk)
    find_package(Threads REQUIRED)
    target_link_libraries(aliro_test_harness PUBLIC Threads::Threads)
    foreach(t span_test ndef_pack_test ndef_unpack_test)
        add_executable(${t} ${T}/${t}.cpp)
        target_link_libraries(${t} PRIVATE ddk)
    endforeach()
    foreach(t aliro_fast_flow_test aliro_standard_flow_test aliro_stepup_parser_test aliro_stepup_flow_test
              aliro_ble_message_test aliro_ble_advertising_test aliro_ble_security_test aliro_ble_flow_test
              aliro_uwb_flow_test)
        add_executable(${t} ${T}/${t}.cpp)
        target_link_libraries(${t} PRIVATE aliro_test_harness Catch2::Catch2WithMain)
    endforeach()
endif()
