add_executable(m12_events_and_architecture_demo
    examples/m12_events_and_architecture_demo.c
    examples/event_bus.c
    examples/logger.c
    examples/embedded_assert.c
    ../10-semi-oop-and-library-design/examples/led.c
    ../09-hal-and-drivers/examples/hal_gpio_win.c
)
target_include_directories(m12_events_and_architecture_demo PRIVATE
    ../10-semi-oop-and-library-design/examples
    ../09-hal-and-drivers/examples
)
target_link_libraries(m12_events_and_architecture_demo PRIVATE strict_c_flags)

add_executable(test_m12_events_and_architecture
    tests/test_m12_events_and_architecture.c
    examples/event_bus.c
    examples/logger.c
    examples/embedded_assert.c
)
target_link_libraries(test_m12_events_and_architecture PRIVATE strict_c_flags)
add_test(NAME test_m12_events_and_architecture COMMAND test_m12_events_and_architecture)
