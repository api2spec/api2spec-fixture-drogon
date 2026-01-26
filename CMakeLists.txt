cmake_minimum_required(VERSION 3.15)
project(api2spec-fixture-drogon)

set(CMAKE_CXX_STANDARD 17)

find_package(Drogon REQUIRED)

add_executable(server main.cpp)
target_link_libraries(server Drogon::Drogon)

# Testing
option(BUILD_TESTS "Build tests" OFF)

if(BUILD_TESTS)
    enable_testing()
    find_package(GTest REQUIRED)

    add_executable(integration_tests tests/integration_test.cpp)
    target_link_libraries(integration_tests
        Drogon::Drogon
        GTest::gtest
        GTest::gtest_main
        pthread
    )

    include(GoogleTest)
    gtest_discover_tests(integration_tests)
endif()
