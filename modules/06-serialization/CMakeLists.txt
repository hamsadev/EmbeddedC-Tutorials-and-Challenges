add_executable(m06_serialization_demo
    examples/m06_serialization_demo.c
    examples/telemetry_codec.c
)
target_link_libraries(m06_serialization_demo PRIVATE strict_c_flags)

add_executable(test_m06_serialization
    tests/test_m06_serialization.c
    examples/telemetry_codec.c
)
target_link_libraries(test_m06_serialization PRIVATE strict_c_flags)
add_test(NAME test_m06_serialization COMMAND test_m06_serialization)
