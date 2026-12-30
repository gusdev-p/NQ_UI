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

if(WIN32)
    set(NQ_WEBVIEW2_ROOT "" CACHE PATH "Root directory of the Microsoft WebView2 SDK")
    if(NOT NQ_WEBVIEW2_ROOT AND DEFINED ENV{USERPROFILE} AND NOT "$ENV{USERPROFILE}" STREQUAL "")
        set(_NQ_WEBVIEW2_NUGET_ROOT "$ENV{USERPROFILE}/.nuget/packages/microsoft.web.webview2")
        if(IS_DIRECTORY "${_NQ_WEBVIEW2_NUGET_ROOT}")
            file(GLOB _NQ_WEBVIEW2_PACKAGE_VERSIONS LIST_DIRECTORIES TRUE "${_NQ_WEBVIEW2_NUGET_ROOT}/*")
            list(SORT _NQ_WEBVIEW2_PACKAGE_VERSIONS COMPARE NATURAL ORDER DESCENDING)
            foreach(_NQ_WEBVIEW2_PACKAGE_VERSION IN LISTS _NQ_WEBVIEW2_PACKAGE_VERSIONS)
                if(IS_DIRECTORY "${_NQ_WEBVIEW2_PACKAGE_VERSION}")
                    get_filename_component(_NQ_WEBVIEW2_VERSION "${_NQ_WEBVIEW2_PACKAGE_VERSION}" NAME)
                    set(NQ_WEBVIEW2_ROOT "${_NQ_WEBVIEW2_PACKAGE_VERSION}")
                    message(STATUS "Using Microsoft WebView2 NuGet SDK version ${_NQ_WEBVIEW2_VERSION} at ${NQ_WEBVIEW2_ROOT}")
                    break()
                endif()
            endforeach()
        endif()
    endif()

    find_path(NQ_WEBVIEW2_INCLUDE_DIR WebView2.h
        HINTS
            "${NQ_WEBVIEW2_ROOT}"
            "$ENV{WEBVIEW2_SDK_ROOT}"
            "$ENV{WEBVIEW2_ROOT}"
        PATH_SUFFIXES build/native/include native/include
    )

    if(CMAKE_GENERATOR_PLATFORM MATCHES "ARM64" OR CMAKE_SYSTEM_PROCESSOR MATCHES "ARM64|aarch64")
        set(NQ_WEBVIEW2_ARCH arm64)
    elseif(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(NQ_WEBVIEW2_ARCH x64)
    else()
        set(NQ_WEBVIEW2_ARCH x86)
    endif()

    find_file(NQ_WEBVIEW2_LOADER_IMPORT_LIBRARY
        NAMES WebView2Loader.dll.a WebView2Loader.dll.lib
        HINTS
            "${NQ_WEBVIEW2_ROOT}"
            "$ENV{WEBVIEW2_SDK_ROOT}"
            "$ENV{WEBVIEW2_ROOT}"
        PATH_SUFFIXES "build/native/${NQ_WEBVIEW2_ARCH}" "native/${NQ_WEBVIEW2_ARCH}"
    )

    find_file(NQ_WEBVIEW2_LOADER_DLL
        NAMES WebView2Loader.dll
        HINTS
            "${NQ_WEBVIEW2_ROOT}"
            "$ENV{WEBVIEW2_SDK_ROOT}"
            "$ENV{WEBVIEW2_ROOT}"
        PATH_SUFFIXES
            "build/native/${NQ_WEBVIEW2_ARCH}"
            "runtimes/win-${NQ_WEBVIEW2_ARCH}/native"
            "native/${NQ_WEBVIEW2_ARCH}"
    )

    find_library(NQ_WEBVIEW2_LOADER_STATIC_LIBRARY WebView2LoaderStatic
        HINTS
            "${NQ_WEBVIEW2_ROOT}"
            "$ENV{WEBVIEW2_SDK_ROOT}"
            "$ENV{WEBVIEW2_ROOT}"
        PATH_SUFFIXES "build/native/${NQ_WEBVIEW2_ARCH}" "native/${NQ_WEBVIEW2_ARCH}"
    )

    if(NQ_WEBVIEW2_LOADER_IMPORT_LIBRARY)
        set(NQ_WEBVIEW2_LOADER_LIBRARY "${NQ_WEBVIEW2_LOADER_IMPORT_LIBRARY}")
    else()
        set(NQ_WEBVIEW2_LOADER_LIBRARY "${NQ_WEBVIEW2_LOADER_STATIC_LIBRARY}")
    endif()

    if(NOT NQ_WEBVIEW2_INCLUDE_DIR OR NOT NQ_WEBVIEW2_LOADER_LIBRARY OR NOT NQ_WEBVIEW2_LOADER_DLL)
        message(FATAL_ERROR
            "The Microsoft WebView2 SDK was not found. Install the WebView2 SDK and set NQ_WEBVIEW2_ROOT "
            "to the extracted Microsoft.Web.WebView2 package directory. The WebView2 Runtime alone is not sufficient."
        )
    endif()

    set(NQ_PLATFORM_SOURCES
        api/windows/app.cpp
        api/windows/window.cpp
        api/windows/webview.cpp
        api/windows/dialog.cpp
        api/windows/system.cpp
    )
    set(NQ_PLATFORM_LIBRARIES
        "${NQ_WEBVIEW2_LOADER_LIBRARY}"
        ole32
        shell32
        shlwapi
        advapi32
        dwmapi
        user32
        uuid
    )
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GTKMM REQUIRED IMPORTED_TARGET gtkmm-4.0)
    pkg_check_modules(WEBKIT REQUIRED IMPORTED_TARGET webkitgtk-6.0)
    find_library(UUID_LIBRARY uuid REQUIRED)

    set(NQ_PLATFORM_SOURCES
        api/app.cpp
        api/window.cpp
        api/webview.cpp
        api/dialog.cpp
        api/system.cpp
    )
    set(NQ_PLATFORM_LIBRARIES
        PkgConfig::GTKMM
        PkgConfig::WEBKIT
        ${UUID_LIBRARY}
    )
endif()

# build the app
add_executable(nq-app
    ${NQ_PLATFORM_SOURCES}

    # platform-independent API
    api/api.cpp
    api/argument_parser.cpp

    # your app files here
    src/main.cpp
)

# to include the header files
target_include_directories(nq-app PRIVATE
    include
)
if(WIN32)
    target_include_directories(nq-app PRIVATE "${NQ_WEBVIEW2_INCLUDE_DIR}")
    target_compile_definitions(nq-app PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN WINVER=0x0A00 _WIN32_WINNT=0x0A00)
endif()

# link the dependencies
target_link_libraries(nq-app PRIVATE
    ${NQ_PLATFORM_LIBRARIES}
)
if(WIN32 AND NQ_WEBVIEW2_LOADER_DLL)
    add_custom_command(TARGET nq-app POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${NQ_WEBVIEW2_LOADER_DLL}"
            "$<TARGET_FILE_DIR:nq-app>"
    )
endif()

# set the app output name
set_target_properties(nq-app PROPERTIES
    OUTPUT_NAME "${NQ_OUTPUT_NAME}"
)

# build the test version
if(BUILD_TESTING AND WIN32)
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
        ole32
    )
    add_test(NAME event_tests COMMAND nq-event-tests)

    add_executable(nq-json-tests
        tests/json_tests.cpp
    )
    target_include_directories(nq-json-tests PRIVATE
        include
    )
    add_test(NAME json_tests COMMAND nq-json-tests)

    add_executable(nq-uuid-tests
        tests/uuid_tests.cpp
    )
    target_include_directories(nq-uuid-tests PRIVATE
        include
    )
    target_link_libraries(nq-uuid-tests PRIVATE
        ole32
    )
    add_test(NAME uuid_tests COMMAND nq-uuid-tests)

    add_executable(nq-windows-tests
        tests/windows_tests.cpp
    )
    target_include_directories(nq-windows-tests PRIVATE
        api/windows
    )
    target_compile_definitions(nq-windows-tests PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    add_test(NAME windows_tests COMMAND nq-windows-tests)
endif()
