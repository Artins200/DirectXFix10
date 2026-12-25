cmake_minimum_required(VERSION 3.20)
project(DirectXFix10 VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(DXFIX_BUILD_DLL "Build the Windows d3d11 proxy DLL" ON)
option(DXFIX_BUILD_TESTS "Build native configuration tests" ON)

if(DXFIX_BUILD_DLL)
    if(NOT WIN32)
        message(FATAL_ERROR "The d3d11 proxy requires Windows headers; use -DDXFIX_BUILD_DLL=OFF for native tests")
    endif()

    # x86 stdcall import libraries need decorated exports in addition to the
    # canonical names.  MSVC and MinGW spell the internal symbols differently.
    set(DXFIX_DEF_FILE "src/dxfix11/dxfix11.def")
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
        if(MSVC)
            set(DXFIX_DEF_FILE "src/dxfix11/dxfix11-msvc-x86.def")
        else()
            set(DXFIX_DEF_FILE "src/dxfix11/dxfix11-x86.def")
        endif()
    endif()

    add_library(dxfix11 SHARED
        src/dxfix11/config.cpp
        src/dxfix11/log.cpp
        src/dxfix11/device_wrap.cpp
        src/dxfix11/context_wrap.cpp
        src/dxfix11/stub_device.cpp
        src/dxfix11/dxfix11.cpp
        ${DXFIX_DEF_FILE}
    )
    target_include_directories(dxfix11 PRIVATE src/dxfix11)
    target_compile_definitions(dxfix11 PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    set_target_properties(dxfix11 PROPERTIES
        OUTPUT_NAME "d3d11"
        PREFIX ""
        WINDOWS_EXPORT_ALL_SYMBOLS OFF
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>"
    )

    # The DEF file is intentional: plain dllexport on 32-bit stdcall functions
    # does not provide the required public names.  CMake passes the selected
    # .def source to MSVC as /DEF: and to MinGW as a linker input file.
    if(MSVC)
        target_compile_options(dxfix11 PRIVATE /W4 /permissive-)
    elseif(NOT MINGW)
        message(FATAL_ERROR "Unsupported Windows compiler; use MSVC or MinGW")
    endif()
endif()

if(DXFIX_BUILD_TESTS)
    add_executable(dxfix11_config_tests
        tests/test_config.cpp
        src/dxfix11/config.cpp
    )
    target_include_directories(dxfix11_config_tests PRIVATE src/dxfix11)
    enable_testing()
    add_test(NAME dxfix11_config_tests COMMAND dxfix11_config_tests)

    if(WIN32)
        add_executable(dxfix11_com_tests
            tests/test_com.cpp
            src/dxfix11/device_wrap.cpp
            src/dxfix11/context_wrap.cpp
            src/dxfix11/stub_device.cpp
        )
        target_include_directories(dxfix11_com_tests PRIVATE src/dxfix11)
        target_compile_definitions(dxfix11_com_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
        add_test(NAME dxfix11_com_tests COMMAND dxfix11_com_tests)

        # Keep the COM test executable beside the proxy even with single-config
        # generators, where ProxyPath() otherwise would look in the wrong dir.
        set_target_properties(dxfix11_com_tests PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>")

        if(DXFIX_BUILD_DLL)
            # This executable deliberately does not link d3d11.lib.  It loads
            # the just-built proxy by an absolute path, exercising the same
            # loader and export path used by an application.
            add_executable(dxfix11_proxy_tests tests/test_proxy.cpp)
            target_compile_definitions(dxfix11_proxy_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
            add_dependencies(dxfix11_proxy_tests dxfix11)
            set_target_properties(dxfix11_proxy_tests PROPERTIES
                RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>")
            add_test(NAME dxfix11_proxy_emu_tests COMMAND dxfix11_proxy_tests --emu)
            add_test(NAME dxfix11_proxy_real_tests COMMAND dxfix11_proxy_tests --real)
        endif()
    endif()
endif()
