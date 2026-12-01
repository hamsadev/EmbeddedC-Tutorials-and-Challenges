add_executable(m05_bitwise_demo
    examples/m05_bitwise_demo.c
    examples/bit_ops.c
)
target_link_libraries(m05_bitwise_demo PRIVATE strict_c_flags)

add_executable(test_m05_bitwise
    tests/test_m05_bitwise.c
    examples/bit_ops.c
)
target_link_libraries(test_m05_bitwise PRIVATE strict_c_flags)
add_test(NAME test_m05_bitwise COMMAND test_m05_bitwise)
