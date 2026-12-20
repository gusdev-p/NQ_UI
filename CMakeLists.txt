cmake_minimum_required(VERSION 4.4)
project(nq-app LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(NQ_OUTPUT_NAME "my-app" CACHE STRING "Your app name")
set(NQ_VERSION "1.0.0" CACHE STRING "Your app version")

find_package(PkgConfig REQUIRED)

pkg_check_modules(GTKMM REQUIRED IMPORTED_TARGET gtkmm-4.0)
pkg_check_modules(WEBKIT REQUIRED IMPORTED_TARGET webkitgtk-6.0)

find_library(UUID_LIBRARY uuid REQUIRED)

add_executable(nq-app
    api/app.cpp
    api/window.cpp
    api/webview.cpp
    src/main.cpp
    api/api.cpp
)

target_include_directories(nq-app PRIVATE
    include
)

target_link_libraries(nq-app PRIVATE
    PkgConfig::GTKMM
    PkgConfig::WEBKIT
    ${UUID_LIBRARY}
)

set_target_properties(nq-app PROPERTIES
    OUTPUT_NAME "${NQ_OUTPUT_NAME}"
)

include(CTest)
if(BUILD_TESTING)
    add_executable(nq-api-test
        tests/api_test.cpp
        api/api.cpp
    )
    target_include_directories(nq-api-test PRIVATE include)
    target_link_libraries(nq-api-test PRIVATE PkgConfig::WEBKIT)
    add_test(NAME nq-api-dispatch COMMAND nq-api-test)
endif()
