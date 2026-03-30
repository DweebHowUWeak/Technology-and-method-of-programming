cmake_minimum_required(VERSION 3.10)
project(PressureMonitor)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

option(PM_ENABLE_COVERAGE "Enable coverage instrumentation" OFF)

set(PM_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(PressureMonitorCore
    ${CMAKE_CURRENT_SOURCE_DIR}/src/date.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/measurement.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/parser.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/fileReader.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/storage.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/logger.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/pressureMonitorModel.cpp
)

target_include_directories(PressureMonitorCore PUBLIC ${PM_INCLUDE_DIR})

if(PM_ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(PressureMonitorCore PUBLIC -O0 -g --coverage)
    target_link_options(PressureMonitorCore PUBLIC --coverage)
endif()

find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Widgets REQUIRED)

add_executable(${PROJECT_NAME}
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/cliView.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/qtView.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE ${PM_INCLUDE_DIR})
target_link_libraries(${PROJECT_NAME} PRIVATE PressureMonitorCore Qt${QT_VERSION_MAJOR}::Widgets)

if(UNIX AND NOT APPLE)
    find_package(X11)
    if(X11_FOUND)
        target_compile_definitions(${PROJECT_NAME} PRIVATE PM_HAS_X11=1)
        target_include_directories(${PROJECT_NAME} PRIVATE ${X11_INCLUDE_DIR})
        target_link_libraries(${PROJECT_NAME} PRIVATE ${X11_LIBRARIES})
    endif()
endif()

option(PM_BUILD_TESTS "Build model unit tests" ON)
if(PM_BUILD_TESTS)
    enable_testing()

    add_executable(PressureMonitorModelTests
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/model_tests.cpp
    )

    target_include_directories(PressureMonitorModelTests PRIVATE ${PM_INCLUDE_DIR})
    target_link_libraries(PressureMonitorModelTests PRIVATE PressureMonitorCore)

    if(PM_ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(PressureMonitorModelTests PRIVATE -O0 -g --coverage)
        target_link_options(PressureMonitorModelTests PRIVATE --coverage)
    endif()

    add_test(NAME PressureMonitorModelTests COMMAND PressureMonitorModelTests)
endif()

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/data)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/data
        ${CMAKE_CURRENT_BINARY_DIR}/data
        COMMENT "Copying data files"
    )
endif()
