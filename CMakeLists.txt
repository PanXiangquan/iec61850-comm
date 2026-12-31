cmake_minimum_required(VERSION 3.16)
project(iec61850_stack C)

# 同一份 C11 源码编出 Windows DLL 或 Linux so。
# 麒麟、统信 UOS、openEuler 用系统自带的 gcc/clang 即可，x86_64 与 aarch64 不用改代码。
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
if(UNIX)
  # 测试程序和动态库放在同一目录，Linux 默认不从可执行文件旁边找 so。
  set(CMAKE_BUILD_RPATH "$ORIGIN")
endif()

add_library(iec61850 SHARED
  src/comm/common/diag.c
  src/comm/common/edition.c
  src/comm/common/port.c
  src/comm/common/buf.c
  src/comm/common/eth.c
  src/mms/common/osi.c
  src/comm/model/model.c
  src/comm/model/dataset.c
  src/comm/model/dir.c
  src/comm/model/cb_mms.c
  src/comm/model/data.c
  src/acsi/server/log.c
  src/comm/model/scl.c
  src/acsi/server/control.c
  src/acsi/server/trk.c
  src/acsi/server/report.c
  src/goose/goose.c
  src/sv/sv.c
  src/mms/client/mms_req.c
  src/mms/server/mms.c
  src/mms/server/server.c
  src/mms/client/client.c
  src/mms/common/mms_tls.c
  src/comm/common/sec.c
)
# 四个调用层都按 libiec61850 这个名字加载：Windows 是 .dll，Linux 是 .so，macOS 是 .dylib。
set_target_properties(iec61850 PROPERTIES OUTPUT_NAME "iec61850" PREFIX "lib")
target_include_directories(iec61850
  PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_compile_definitions(iec61850 PRIVATE IEC61850_BUILD)
if(WIN32)
  target_link_libraries(iec61850 PUBLIC ws2_32 secur32 crypt32 bcrypt)
else()
  find_package(Threads REQUIRED)
  target_link_libraries(iec61850 PUBLIC Threads::Threads)
endif()
# Windows 走系统 Schannel，不把 OpenSSL/mbedtls 链进默认 dll。
if(NOT WIN32)
  find_package(OpenSSL QUIET)
  if(OpenSSL_FOUND)
    target_compile_definitions(iec61850 PRIVATE IEC_HAS_OPENSSL)
    target_link_libraries(iec61850 PRIVATE OpenSSL::SSL OpenSSL::Crypto)
  else()
    message(STATUS "OpenSSL not found: MMS TLS stays off on this Unix build")
  endif()
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  include(CheckLibraryExists)
  check_library_exists(c clock_gettime "" IEC_CLOCK_IN_LIBC)
  if(NOT IEC_CLOCK_IN_LIBC)
    target_link_libraries(iec61850 PUBLIC rt)
  endif()
endif()
if(CMAKE_C_COMPILER_ID STREQUAL "GNU" OR CMAKE_C_COMPILER_ID STREQUAL "Clang")
  target_compile_options(iec61850 PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

add_executable(iec61850_test tests/test_main.c)
target_link_libraries(iec61850_test PRIVATE iec61850)
target_include_directories(iec61850_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
if(NOT WIN32)
  find_package(Threads REQUIRED)
  target_link_libraries(iec61850_test PRIVATE Threads::Threads)
endif()
if(CMAKE_C_COMPILER_ID STREQUAL "GNU" OR CMAKE_C_COMPILER_ID STREQUAL "Clang")
  target_compile_options(iec61850_test PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

add_executable(iec61850_demo examples/demo.c)
target_link_libraries(iec61850_demo PRIVATE iec61850)

enable_language(CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_executable(iec61850_demo_cpp examples/demo.cpp)
target_link_libraries(iec61850_demo_cpp PRIVATE iec61850)
target_include_directories(iec61850_demo_cpp PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/wrappers/cpp)

add_executable(iec61850_test_perf tests/test_perf.c)
target_link_libraries(iec61850_test_perf PRIVATE iec61850)
if(NOT WIN32)
  target_link_libraries(iec61850_test_perf PRIVATE Threads::Threads)
endif()

add_executable(iec61850_test_stress tests/test_stress.c)
target_link_libraries(iec61850_test_stress PRIVATE iec61850)
if(NOT WIN32)
  target_link_libraries(iec61850_test_stress PRIVATE Threads::Threads)
endif()

enable_testing()
add_test(NAME function COMMAND iec61850_test ${CMAKE_CURRENT_SOURCE_DIR}/tests/demo.icd)
add_test(NAME perf COMMAND iec61850_test_perf ${CMAKE_CURRENT_SOURCE_DIR}/tests/demo.icd)
add_test(NAME stress COMMAND iec61850_test_stress ${CMAKE_CURRENT_SOURCE_DIR}/tests/demo.icd)
set_tests_properties(function PROPERTIES TIMEOUT 120)
set_tests_properties(perf PROPERTIES TIMEOUT 600)
set_tests_properties(stress PROPERTIES TIMEOUT 3600)
