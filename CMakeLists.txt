cmake_minimum_required(VERSION 3.10)

set(PROJECT_NAME ProteyTask)
set(PROJECT_VERSION 1.0.0)
set(TARGET protey_task)
set(SOURCE_LIST
    src/main.cpp
    src/app.cpp
    src/config.cpp
    src/utils.cpp
    src/application_data.cpp
)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(${PROJECT_NAME}, VERSION ${PROJECT_VERSION})

add_executable(${TARGET} ${SOURCE_LIST})

target_include_directories(${TARGET} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
