cmake_minimum_required(VERSION 3.20)
project(POS LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

include(FetchContent)
set(BOOST_DI_OPT_INSTALL OFF CACHE BOOL "" FORCE)
set(BOOST_DI_OPT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(BOOST_DI_OPT_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(boost_di
        URL https://codeload.github.com/boost-ext/di/tar.gz/refs/tags/v1.3.2
)
FetchContent_MakeAvailable(boost_di)

add_library(pos_domain
        src/domain/Model.cpp
        src/domain/Gradebook.cpp
        src/domain/Result_service.cpp
)
target_include_directories(pos_domain PUBLIC include)

add_library(pos_application src/application/Evaluation_facade.cpp)
target_link_libraries(pos_application PUBLIC pos_domain)

add_library(pos_adapters
        src/adapters/In_memory_repository.cpp
        src/adapters/Csv_result_exporter.cpp
        src/adapters/Console_app.cpp
)
target_link_libraries(pos_adapters PUBLIC pos_application)

add_executable(POS main.cpp)
target_link_libraries(POS PRIVATE pos_adapters Boost.DI)

include(CTest)
if(BUILD_TESTING)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(googletest
            URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.15.2
    )
    FetchContent_MakeAvailable(googletest)
    add_executable(pos_tests
            tests/test_model.cpp
            tests/test_gradebook.cpp
            tests/test_results.cpp
            tests/test_facade.cpp
            tests/test_csv.cpp
            tests/test_console.cpp
            tests/test_di.cpp
    )
    target_include_directories(pos_tests PRIVATE tests)
    target_link_libraries(pos_tests PRIVATE pos_adapters Boost.DI GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(pos_tests)
endif()
