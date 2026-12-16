cmake_minimum_required(VERSION 4.4)
project(nq-app)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(NQ_OUTPUT_NAME "my-app" CACHE STRING "Your app name")
set(NQ_VERSION "1.0.0" CACHE STRING "Your app version")

find_package(PkgConfig REQUIRED)

pkg_check_modules(GTKMM REQUIRED IMPORTED_TARGET gtkmm-4.0)
pkg_check_modules(WEBKIT REQUIRED IMPORTED_TARGET webkitgtk-6.0)

add_executable(nq-app
        include/nq-api/app/app.hpp
        api/app.cpp
        include/nq-api/window/window.hpp
        api/window.cpp
        include/nq-api/webview/webview.hpp
        api/webview.cpp
        include/nq-api/exceptions/webview/webview-exceptions.hpp
        src/main.cpp
        include/nq-ui.hpp
)

target_include_directories(nq-app PRIVATE
    include
)

target_link_libraries(nq-app PRIVATE
    PkgConfig::GTKMM
    PkgConfig::WEBKIT
)

set_target_properties(nq-app PROPERTIES
    OUTPUT_NAME "${NQ_OUTPUT_NAME}"
)
