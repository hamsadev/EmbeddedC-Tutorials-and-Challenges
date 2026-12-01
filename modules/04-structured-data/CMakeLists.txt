add_executable(m04_student_db_demo
    examples/m04_student_db_demo.c
    examples/student_db.c
)
target_link_libraries(m04_student_db_demo PRIVATE strict_c_flags)

add_module_example(m04_padding_and_alignment examples/m04_padding_and_alignment.c)

add_executable(test_m04_structured_data
    tests/test_m04_structured_data.c
    examples/student_db.c
)
target_link_libraries(test_m04_structured_data PRIVATE strict_c_flags)
add_test(NAME test_m04_structured_data COMMAND test_m04_structured_data)
