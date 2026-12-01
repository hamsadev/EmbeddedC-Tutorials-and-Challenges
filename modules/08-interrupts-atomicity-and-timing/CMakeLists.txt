add_executable(m08_atomicity_and_tick_demo
    examples/m08_atomicity_and_tick_demo.c
    examples/critical_section_win.c
    examples/spsc_ring.c
    examples/sys_tick.c
)
target_link_libraries(m08_atomicity_and_tick_demo PRIVATE strict_c_flags)

add_executable(test_m08_atomicity_and_timing
    tests/test_m08_atomicity_and_timing.c
    examples/critical_section_win.c
    examples/spsc_ring.c
    examples/sys_tick.c
)
target_link_libraries(test_m08_atomicity_and_timing PRIVATE strict_c_flags)
add_test(NAME test_m08_atomicity_and_timing COMMAND test_m08_atomicity_and_timing)
