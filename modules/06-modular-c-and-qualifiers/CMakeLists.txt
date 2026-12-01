add_executable(m06_modular_and_qualifiers
    examples/m06_modular_and_qualifiers.c
    examples/counter_module.c
)
target_link_libraries(m06_modular_and_qualifiers PRIVATE strict_c_flags)

add_executable(test_m06_qualifiers
    tests/test_m06_qualifiers.c
    examples/counter_module.c
)
target_link_libraries(test_m06_qualifiers PRIVATE strict_c_flags)
add_test(NAME test_m06_qualifiers COMMAND test_m06_qualifiers)
