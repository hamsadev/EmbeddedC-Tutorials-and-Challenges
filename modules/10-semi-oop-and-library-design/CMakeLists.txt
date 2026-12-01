add_executable(m10_library_design_demo
    examples/m10_library_design_demo.c
    examples/led.c
    examples/key.c
    examples/key_pool.c
    ../09-hal-and-drivers/examples/hal_gpio_win.c
)
target_include_directories(m10_library_design_demo PRIVATE ../09-hal-and-drivers/examples)
target_link_libraries(m10_library_design_demo PRIVATE strict_c_flags)

add_executable(test_m10_library_design
    tests/test_m10_library_design.c
    examples/led.c
    examples/key.c
    examples/key_pool.c
    ../09-hal-and-drivers/examples/hal_gpio_win.c
)
target_include_directories(test_m10_library_design PRIVATE ../09-hal-and-drivers/examples)
target_link_libraries(test_m10_library_design PRIVATE strict_c_flags)
add_test(NAME test_m10_library_design COMMAND test_m10_library_design)
