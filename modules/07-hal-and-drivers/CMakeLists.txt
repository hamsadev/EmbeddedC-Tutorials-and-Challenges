add_executable(m07_hal_led_key_demo
    examples/m07_hal_led_key_demo.c
    examples/hal_gpio_win.c
    examples/led.c
    examples/key.c
)
target_link_libraries(m07_hal_led_key_demo PRIVATE strict_c_flags)

add_executable(test_m07_hal_drivers
    tests/test_m07_hal_drivers.c
    examples/hal_gpio_win.c
    examples/led.c
    examples/key.c
)
target_link_libraries(test_m07_hal_drivers PRIVATE strict_c_flags)
add_test(NAME test_m07_hal_drivers COMMAND test_m07_hal_drivers)
