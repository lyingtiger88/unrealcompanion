cmake_minimum_required(VERSION 3.21)
project(UCPCore VERSION 0.1.0 LANGUAGES CXX)

option(UCP_BUILD_TESTS "Build UCP Core tests" ON)

find_path(SODIUM_INCLUDE_DIR sodium.h REQUIRED)
find_library(SODIUM_LIBRARY NAMES sodium libsodium REQUIRED)
find_path(ZSTD_INCLUDE_DIR zstd.h REQUIRED)
find_library(ZSTD_LIBRARY NAMES zstd libzstd REQUIRED)

add_library(ucp_core
    src/UCPFile.cpp
)
target_include_directories(ucp_core
    PUBLIC include
    PRIVATE ${SODIUM_INCLUDE_DIR} ${ZSTD_INCLUDE_DIR}
)
target_compile_features(ucp_core PUBLIC cxx_std_17)
target_link_libraries(ucp_core PUBLIC ${SODIUM_LIBRARY} ${ZSTD_LIBRARY})
target_compile_definitions(ucp_core PRIVATE UCP_CORE_BUILD=1)

if(MSVC)
    target_compile_options(ucp_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(ucp_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()

if(UCP_BUILD_TESTS)
    enable_testing()
    add_executable(ucp_core_tests tests/UCPFileTests.cpp)
    target_link_libraries(ucp_core_tests PRIVATE ucp_core)
    add_test(NAME ucp_core_tests COMMAND ucp_core_tests)
endif()
