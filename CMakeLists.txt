cmake_minimum_required(VERSION 3.10)
project(RadarProject)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

file(GLOB SOURCES CONFIGURE_DEPENDS "*.cpp")

add_executable(main ${SOURCES})

include(CTest)

if(BUILD_TESTING)
    add_executable(app_config_tests
        tests/AppConfigTest.cpp
        AppConfig.cpp
    )
    target_include_directories(app_config_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME app_config_tests COMMAND app_config_tests)

    add_executable(data_process_tests
        tests/DataProcessTest.cpp
        DataProcess.cpp
    )
    target_include_directories(data_process_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME data_process_tests COMMAND data_process_tests)

    add_executable(simulation_tests
        tests/SimulationTest.cpp
        Simulation.cpp
    )
    target_include_directories(simulation_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME simulation_tests COMMAND simulation_tests)
endif()
