add_executable(m05_serialization_demo
    examples/m05_serialization_demo.c
    examples/telemetry_codec.c
)
target_link_libraries(m05_serialization_demo PRIVATE strict_c_flags)

add_executable(test_m05_serialization
    tests/test_m05_serialization.c
    examples/telemetry_codec.c
)
target_link_libraries(test_m05_serialization PRIVATE strict_c_flags)
add_test(NAME test_m05_serialization COMMAND test_m05_serialization)
