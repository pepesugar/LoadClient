# Тесты: консольный прогон без Qt6::Test (проверки через testutil.h).
add_executable(load_tests
    test_main.cpp
    test_db_connector.cpp
    test_load_rows_builder.cpp
)
target_link_libraries(load_tests PRIVATE
    Qt6::Core
    db_module
    load_management
)
add_test(NAME load_tests COMMAND load_tests)
