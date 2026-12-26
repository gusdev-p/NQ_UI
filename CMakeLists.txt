cmake_minimum_required(VERSION 4.4)

# your CMake project name
project(nq-app LANGUAGES CXX C)

# for tests
include(CTest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# default information
set(NQ_OUTPUT_NAME "my-app" CACHE STRING "Your app name")
set(NQ_VERSION "1.0.0" CACHE STRING "Your app version")

find_package(PkgConfig REQUIRED)

# find dependencies
pkg_check_modules(GTKMM REQUIRED IMPORTED_TARGET gtkmm-4.0)
pkg_check_modules(WEBKIT REQUIRED IMPORTED_TARGET webkitgtk-6.0)

find_library(UUID_LIBRARY uuid REQUIRED)

# build the app
add_executable(nq-app
    # the API
    api/app.cpp
    api/window.cpp
    api/webview.cpp
    api/api.cpp
    api/dialog.cpp
    api/system.cpp
    api/argument_parser.cpp

    # your app files here
    src/main.cpp
)

# to include the header files
target_include_directories(nq-app PRIVATE
    include
)

# link the dependencies
target_link_libraries(nq-app PRIVATE
    PkgConfig::GTKMM
    PkgConfig::WEBKIT
    ${UUID_LIBRARY}
)

# set the app output name
set_target_properties(nq-app PROPERTIES
    OUTPUT_NAME "${NQ_OUTPUT_NAME}"
)

# build the test version
if(BUILD_TESTING)
    add_executable(nq-api-tests
        tests/api_tests.cpp
        api/api.cpp
        include/nq-api/utils/executer.hpp
    )

    target_include_directories(nq-api-tests PRIVATE
        include
    )
    target_compile_definitions(nq-api-tests PRIVATE
        NQ_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    )

    add_test(NAME api_tests COMMAND nq-api-tests)

    add_executable(nq-event-tests
        tests/event_tests.cpp
    )
    target_include_directories(nq-event-tests PRIVATE
        include
    )
    target_link_libraries(nq-event-tests PRIVATE
        ${UUID_LIBRARY}
    )
    add_test(NAME event_tests COMMAND nq-event-tests)

    add_executable(nq-json-tests
        tests/json_tests.cpp
    )
    target_include_directories(nq-json-tests PRIVATE
        include
    )
    target_link_libraries(nq-json-tests PRIVATE
        PkgConfig::WEBKIT
    )
    add_test(NAME json_tests COMMAND nq-json-tests)

    add_executable(nq-uuid-tests
        tests/uuid_tests.cpp
    )
    target_include_directories(nq-uuid-tests PRIVATE
        include
    )
    target_link_libraries(nq-uuid-tests PRIVATE
        ${UUID_LIBRARY}
    )
    add_test(NAME uuid_tests COMMAND nq-uuid-tests)
endif()
