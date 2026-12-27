cmake_minimum_required(VERSION 3.20)
project(PortPilot VERSION 0.12.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(CTest)

if(MSVC)
    add_compile_options(/utf-8 /W4 /permissive-)
endif()

# 核心逻辑与 Windows 采集层分开，使菜单与查询可以用固定数据测试。
add_library(portpilot_core STATIC
    src/cli.cpp
    src/watch.cpp
    src/watch_state.cpp
    src/json_report.cpp
    src/menu.cpp
    src/port_inspector.cpp
    src/report.cpp
)
target_include_directories(portpilot_core PUBLIC include)
target_compile_definitions(portpilot_core PRIVATE PORTPILOT_VERSION="${PROJECT_VERSION}")

if(WIN32)
    add_library(portpilot_windows STATIC
        src/process_utils.cpp
        src/tcp_scanner.cpp
        src/udp_scanner.cpp
    )
    target_include_directories(portpilot_windows PUBLIC include)
    target_compile_definitions(portpilot_windows PRIVATE
        WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0a00
    )
    target_link_libraries(portpilot_windows PRIVATE iphlpapi ws2_32)

    add_executable(PortPilot src/main.cpp)
    target_link_libraries(PortPilot PRIVATE portpilot_core portpilot_windows)
else()
    message(STATUS "PortPilot.exe requires Windows. Building portable logic only.")
endif()

if(BUILD_TESTING)
    add_executable(portpilot_tests tests/core_tests.cpp)
    target_link_libraries(portpilot_tests PRIVATE portpilot_core)
    add_test(NAME core COMMAND portpilot_tests)
    add_executable(portpilot_cli_tests tests/cli_tests.cpp)
    target_link_libraries(portpilot_cli_tests PRIVATE portpilot_core)
    target_compile_definitions(portpilot_cli_tests PRIVATE PORTPILOT_VERSION="${PROJECT_VERSION}")
    add_test(NAME cli COMMAND portpilot_cli_tests)
    add_executable(portpilot_watch_tests tests/watch_tests.cpp)
    target_include_directories(portpilot_watch_tests PRIVATE src)
    target_link_libraries(portpilot_watch_tests PRIVATE portpilot_core)
    add_test(NAME watch COMMAND portpilot_watch_tests)
    set_tests_properties(core cli watch PROPERTIES TIMEOUT 10)

    if(WIN32)
        add_test(NAME version COMMAND PortPilot --version)
        set_tests_properties(version PROPERTIES PASS_REGULAR_EXPRESSION "${PROJECT_VERSION}" TIMEOUT 5)
        add_executable(portpilot_loopback tests/windows_loopback.cpp)
        target_include_directories(portpilot_loopback PRIVATE src)
        target_link_libraries(portpilot_loopback PRIVATE portpilot_core portpilot_windows ws2_32)
        add_test(NAME loopback COMMAND portpilot_loopback)
        set_tests_properties(loopback PROPERTIES TIMEOUT 20)
    endif()
endif()

add_library(portpilot_dashboard STATIC src/desktop/dashboard.cpp src/desktop/details.cpp)
target_include_directories(portpilot_dashboard PUBLIC src src/desktop)
target_link_libraries(portpilot_dashboard PUBLIC portpilot_core)
if(WIN32)
    enable_language(RC)
    add_executable(PortPilotDesktop WIN32 src/desktop/window.cpp assets/portpilot.rc)
    target_include_directories(PortPilotDesktop PRIVATE assets)
    target_compile_definitions(PortPilotDesktop PRIVATE PORTPILOT_VERSION="${PROJECT_VERSION}")
    target_compile_definitions(PortPilotDesktop PRIVATE
        UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0a00)
    if(MINGW)
        target_link_options(PortPilotDesktop PRIVATE "-Wl,--subsystem,windows")
    endif()
    target_link_libraries(PortPilotDesktop PRIVATE portpilot_dashboard portpilot_windows gdi32 user32 dwmapi)
endif()
if(BUILD_TESTING)
    add_executable(portpilot_dashboard_tests tests/dashboard_tests.cpp)
    target_link_libraries(portpilot_dashboard_tests PRIVATE portpilot_dashboard)
    add_test(NAME dashboard COMMAND portpilot_dashboard_tests)
    add_executable(portpilot_details_tests tests/details_tests.cpp)
    target_link_libraries(portpilot_details_tests PRIVATE portpilot_dashboard)
    add_test(NAME details COMMAND portpilot_details_tests)
endif()
