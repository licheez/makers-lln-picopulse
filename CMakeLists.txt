cmake_minimum_required(VERSION 3.21)

project(PicoPulse LANGUAGES CXX)

option(PICOPULSE_NATIVE_TESTS "Build native unit tests" ON)
option(PICOPULSE_COVERAGE "Enable GCC line coverage for native tests" OFF)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(picopulse STATIC
        src/PicoPulse.h
        src/PicoPulse.cpp
        src/infrastructure/ArduinoAdapter.h
        src/infrastructure/ArduinoAdapter.cpp
)
target_include_directories(picopulse PUBLIC src)
target_compile_features(picopulse PUBLIC cxx_std_11)
if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(picopulse PRIVATE -Wall -Wextra -Wpedantic)
endif ()

if (PICOPULSE_COVERAGE AND (NOT PICOPULSE_NATIVE_TESTS OR CMAKE_CROSSCOMPILING))
    message(FATAL_ERROR "PICOPULSE_COVERAGE requires a native test build.")
endif ()

if (PICOPULSE_NATIVE_TESTS)
    if (CMAKE_CROSSCOMPILING)
        message(FATAL_ERROR "Use the native-tests preset to run host tests.")
    endif ()

    include(FetchContent)
    FetchContent_Declare(googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG release-1.12.1
            GIT_SHALLOW TRUE
    )
    set(BUILD_GMOCK OFF CACHE BOOL "Build Google Mock")
    set(INSTALL_GTEST OFF CACHE BOOL "Install Google Test with PicoPulse")
    set(gtest_force_shared_crt ON CACHE BOOL "Use the shared MSVC runtime")
    function(picopulse_add_googletest)
        # Google Test 1.12.1 declares CMake 3.5 policy compatibility.
        if (CMAKE_VERSION VERSION_GREATER_EQUAL 4.0
                AND "${CMAKE_POLICY_VERSION_MINIMUM}" VERSION_LESS 3.10)
            set(CMAKE_POLICY_VERSION_MINIMUM 3.10)
        endif ()
        FetchContent_MakeAvailable(googletest)
    endfunction()
    picopulse_add_googletest()

    # Compile the production adapter against the simulated Arduino core on the host.
    target_include_directories(picopulse PRIVATE tests/support)

    enable_testing()
    add_executable(picopulse_tests
            tests/SmokeTests.cpp
            tests/ArduinoAdapterTests.cpp
            tests/PicoPulseTests.cpp
            tests/support/Arduino.h
            tests/support/FakeArduino.h
            tests/support/FakeArduino.cpp
    )
    target_link_libraries(picopulse_tests PRIVATE picopulse GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(picopulse_tests)

    if (PICOPULSE_COVERAGE)
        if (NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            message(FATAL_ERROR "The native-coverage preset requires GCC and its matching gcov.")
        endif ()

        target_compile_options(picopulse PRIVATE --coverage)
        target_compile_options(picopulse_tests PRIVATE --coverage)
        target_link_options(picopulse_tests PRIVATE --coverage)

        execute_process(
                COMMAND "${CMAKE_CXX_COMPILER}" -print-prog-name=gcov
                OUTPUT_VARIABLE PICOPULSE_GCOV
                OUTPUT_STRIP_TRAILING_WHITESPACE
                COMMAND_ERROR_IS_FATAL ANY
        )
        if (NOT IS_ABSOLUTE "${PICOPULSE_GCOV}")
            get_filename_component(compiler_directory "${CMAKE_CXX_COMPILER}" DIRECTORY)
            find_program(gcov_path NAMES "${PICOPULSE_GCOV}"
                    HINTS "${compiler_directory}" REQUIRED)
            set(PICOPULSE_GCOV "${gcov_path}")
        endif ()
        file(TO_CMAKE_PATH "${PICOPULSE_GCOV}" PICOPULSE_GCOV)

        add_custom_target(coverage
                COMMAND "${CMAKE_COMMAND}"
                "-DPROJECT_ROOT=${CMAKE_CURRENT_SOURCE_DIR}"
                "-DBUILD_ROOT=${CMAKE_CURRENT_BINARY_DIR}"
                "-DCTEST_COMMAND=${CMAKE_CTEST_COMMAND}"
                "-DGCOV_COMMAND=${PICOPULSE_GCOV}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/coverage.cmake"
                DEPENDS picopulse_tests
                USES_TERMINAL
                VERBATIM
        )
    endif ()
elseif (CMAKE_SYSTEM_PROCESSOR STREQUAL "avr")
    target_compile_options(picopulse PRIVATE -Os)
    target_include_directories(picopulse PUBLIC "${ARDUINO_CORE}" "${ARDUINO_VARIANT}")
    target_compile_definitions(picopulse PUBLIC
            "F_CPU=${ARDUINO_F_CPU}"
            "ARDUINO=${ARDUINO_VERSION}"
            "ARDUINO_${ARDUINO_BOARD}"
            ARDUINO_ARCH_AVR
    )

    # Arduino CLI compiles the sketch's src tree recursively without library metadata.
    set(smoke_sketch "${CMAKE_CURRENT_BINARY_DIR}/BuildSmokeTest")
    add_custom_target(arduino-smoke ALL
            COMMAND "${CMAKE_COMMAND}" -E rm -rf "${smoke_sketch}/src"
            COMMAND "${CMAKE_COMMAND}" -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/extras/validation/BuildSmokeTest" "${smoke_sketch}"
            COMMAND "${CMAKE_COMMAND}" -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/src" "${smoke_sketch}/src"
            COMMAND "${ARDUINO_CLI}" compile --fqbn "${ARDUINO_FQBN}"
            --build-path "${CMAKE_CURRENT_BINARY_DIR}/smoke"
            "${smoke_sketch}"
            USES_TERMINAL
            VERBATIM
    )
else ()
    message(FATAL_ERROR "Select native-tests, native-coverage or arduino-avr.")
endif ()
