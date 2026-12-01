add_executable(m11_callbacks_and_polymorphism_demo
    examples/m11_callbacks_and_polymorphism_demo.c
    examples/key_callback.c
    examples/byte_stream.c
    ../10-semi-oop-and-library-design/examples/led.c
    ../10-semi-oop-and-library-design/examples/key.c
    ../09-hal-and-drivers/examples/hal_gpio_win.c
)
target_include_directories(m11_callbacks_and_polymorphism_demo PRIVATE
    ../10-semi-oop-and-library-design/examples
    ../09-hal-and-drivers/examples
)
target_link_libraries(m11_callbacks_and_polymorphism_demo PRIVATE strict_c_flags)

add_executable(test_m11_callbacks_and_polymorphism
    tests/test_m11_callbacks_and_polymorphism.c
    examples/key_callback.c
    examples/byte_stream.c
    ../10-semi-oop-and-library-design/examples/led.c
    ../10-semi-oop-and-library-design/examples/key.c
    ../09-hal-and-drivers/examples/hal_gpio_win.c
)
target_include_directories(test_m11_callbacks_and_polymorphism PRIVATE
    ../10-semi-oop-and-library-design/examples
    ../09-hal-and-drivers/examples
)
target_link_libraries(test_m11_callbacks_and_polymorphism PRIVATE strict_c_flags)
add_test(NAME test_m11_callbacks_and_polymorphism COMMAND test_m11_callbacks_and_polymorphism)
