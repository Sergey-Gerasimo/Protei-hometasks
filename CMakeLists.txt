cmake_minimum_required(VERSION 3.10)

set(PROJECT_NAME LteSimulation)
set(PROJECT_VERSION 1.0.0)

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

# Внешняя зависимость: JSON for Modern C++
include(FetchContent)
FetchContent_Declare(
  json
  URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(json)

# Google Test для модульных тестов
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(googletest)

# Общая библиотека (ядро функциональности)
set(COMMON_SOURCES
    src/logger.cpp
    src/thread_pool.cpp
    src/utils.cpp
    src/network_config.cpp
    src/config.cpp
    src/application_data.cpp
    src/lte_client.cpp
    src/cmd_args.cpp
)

add_library(common_lib STATIC ${COMMON_SOURCES})
target_include_directories(common_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(common_lib PUBLIC pthread nlohmann_json::nlohmann_json)

# Клиент UE
add_executable(ue
    src/ue_main.cpp
    src/ue_commands.cpp
    src/app.cpp
)
target_link_libraries(ue PRIVATE common_lib)

# Сервер LTE
add_executable(lte_server
    src/lte_server_main.cpp
    src/lte_server.cpp
    src/mme.cpp
    src/enb.cpp
    src/hlr_vlr.cpp
)
target_link_libraries(lte_server PRIVATE common_lib)

# Тесты (по желанию)
add_subdirectory(tests)
