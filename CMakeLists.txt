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
    src/connection_test.cpp
    src/resource_test.cpp
    src/server_client.cpp
    src/logger.cpp
    src/cmd_args.cpp
    src/server_config.cpp
    src/network_config.cpp
)

set(SERVER_SOURCE
    src/server.cpp
    src/logger.cpp
    src/server_main.cpp
    src/network_config.cpp
    src/server_config.cpp
    src/cmd_args.cpp
    src/config.cpp
    src/utils.cpp
    src/app.cpp
    src/config.cpp
    src/utils.cpp
    src/application_data.cpp
    src/connection_test.cpp
    src/resource_test.cpp
    src/server_client.cpp
    src/logger.cpp
    src/cmd_args.cpp
    src/server_config.cpp
    src/network_config.cpp
    src/thread_pool.cpp
)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ENABLE_ASAN "Enable AddressSanitizer" OFF)

if(ENABLE_ASAN)
    message(STATUS "AddressSanitizer is enabled")
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
endif()

project(${PROJECT_NAME} VERSION ${PROJECT_VERSION})
enable_testing()

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(googletest)
set(LIB_SOURCES ${SOURCE_LIST})
list(REMOVE_ITEM LIB_SOURCES "src/main.cpp")

add_library(app_lib STATIC ${LIB_SOURCES})
target_include_directories(app_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(${TARGET} src/main.cpp)
target_link_libraries(${TARGET} PRIVATE app_lib)

add_subdirectory(tests)

add_executable(server ${SERVER_SOURCE})
target_include_directories(server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
