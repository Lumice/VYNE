shvi_engine_library()
shvi_sim_runner()
install(TARGETS shvi_sim RUNTIME DESTINATION tools)

add_test(NAME sim_hello_engine_hash COMMAND shvi_sim $<TARGET_FILE:hello_engine> --frames 400 --frame-ms 16
         --expect "SDK = 0x" --expect "hello_engine: running on GTA VI (simulated)")
add_test(NAME sim_trainer_menu COMMAND shvi_sim $<TARGET_FILE:trainer> --frames 240 --bind-all --draw
         --key 30:F4 --key 60:Down --expect "trainer: started")
add_test(NAME sim_guard_latch COMMAND shvi_sim $<TARGET_FILE:menu_demo> --frames 120 --block-at 60
         --expect "online guard latched")

add_executable(shvi_engine_tests tests/engine/engine_tests.cpp ${SHVI_ROOT}/platforms/ps5/runtime/pad_map.c)
_shvi_target_defaults(shvi_engine_tests)
target_include_directories(shvi_engine_tests PRIVATE ${SHVI_ROOT}/platforms/ps5/runtime)
target_link_libraries(shvi_engine_tests PRIVATE shvi_engine)
add_test(NAME engine_unit COMMAND shvi_engine_tests)

function(shvi_ps5_dryrun_test name mod_source)
  add_executable(${name} ${mod_source} ${SHVI_ENGINE_SOURCES} ${SHVI_PS5_RUNTIME_SOURCES})
  _shvi_target_defaults(${name})
  target_include_directories(${name} PRIVATE ${SHVI_ROOT}/platforms/ps5/runtime)
  add_test(NAME ${name} COMMAND ${name} ${ARGN})
endfunction()
shvi_ps5_dryrun_test(ps5_dryrun_hello samples/hello_engine/hello_engine.c 2)
set_tests_properties(ps5_dryrun_hello PROPERTIES PASS_REGULAR_EXPRESSION "mod: shvi_plugin_load -> 0.*dry run done")
