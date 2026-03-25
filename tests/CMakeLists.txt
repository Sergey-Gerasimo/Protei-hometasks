add_executable(tests
    test_config.cpp
    test_application_data.cpp
    test_utils.cpp
)

target_link_libraries(tests PRIVATE app_lib gtest_main)
target_include_directories(tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../include)

add_test(NAME AllTests COMMAND tests)
