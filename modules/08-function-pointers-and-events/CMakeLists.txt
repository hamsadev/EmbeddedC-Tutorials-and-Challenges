add_executable(m08_events_and_logger_demo
    examples/m08_events_and_logger_demo.c
    examples/event_bus.c
    examples/logger.c
    examples/key_callback.c
    ../07-hal-and-drivers/examples/hal_gpio_win.c
    ../07-hal-and-drivers/examples/led.c
    ../07-hal-and-drivers/examples/key.c
)
target_link_libraries(m08_events_and_logger_demo PRIVATE strict_c_flags)

add_executable(test_m08_events_and_logger
    tests/test_m08_events_and_logger.c
    examples/event_bus.c
    examples/logger.c
    examples/key_callback.c
    ../07-hal-and-drivers/examples/hal_gpio_win.c
    ../07-hal-and-drivers/examples/led.c
    ../07-hal-and-drivers/examples/key.c
)
target_link_libraries(test_m08_events_and_logger PRIVATE strict_c_flags)
add_test(NAME test_m08_events_and_logger COMMAND test_m08_events_and_logger)
