add_executable(m07_modular_and_qualifiers
    examples/m07_modular_and_qualifiers.c
    examples/counter_module.c
)
target_link_libraries(m07_modular_and_qualifiers PRIVATE strict_c_flags)

add_executable(test_m07_qualifiers
    tests/test_m07_qualifiers.c
    examples/counter_module.c
)
target_link_libraries(test_m07_qualifiers PRIVATE strict_c_flags)
add_test(NAME test_m07_qualifiers COMMAND test_m07_qualifiers)
