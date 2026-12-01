add_executable(m09_hal_gpio_demo
    examples/m09_hal_gpio_demo.c
    examples/hal_gpio_win.c
)
target_link_libraries(m09_hal_gpio_demo PRIVATE strict_c_flags)

add_executable(test_m09_hal_gpio
    tests/test_m09_hal_gpio.c
    examples/hal_gpio_win.c
)
target_link_libraries(test_m09_hal_gpio PRIVATE strict_c_flags)
add_test(NAME test_m09_hal_gpio COMMAND test_m09_hal_gpio)
