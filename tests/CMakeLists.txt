# These tests use generated buffers, never game content. Cartridge arguments are
# optional local files and are not copied into the test fixtures.
foreach(check rom_identity switch_interpolation launcher_identity)
    add_executable(${check}_test ${check}_test.cpp)
    target_compile_options(${check}_test PRIVATE -UNDEBUG)
endforeach()
target_link_libraries(launcher_identity_test PRIVATE SDL2::SDL2)
add_test(NAME rom_identity COMMAND rom_identity_test)
add_test(NAME switch_interpolation COMMAND switch_interpolation_test)
add_test(NAME launcher_identity COMMAND launcher_identity_test "${CMAKE_CURRENT_BINARY_DIR}/launcher-fixture")

add_executable(cart_save_test cart_save_test.cpp ../frontend/platform.cpp)
target_include_directories(cart_save_test PRIVATE ../melonDS/src ../frontend)
target_compile_options(cart_save_test PRIVATE -UNDEBUG)
target_link_libraries(cart_save_test PRIVATE core Threads::Threads)
add_test(NAME cart_save COMMAND cart_save_test)

add_executable(companion_guard_test companion_guard_test.cpp)
target_compile_options(companion_guard_test PRIVATE -UNDEBUG)
target_link_libraries(companion_guard_test PRIVATE pokedaisy_ds SDL2::SDL2)
add_test(NAME companion_guard COMMAND companion_guard_test "${CMAKE_CURRENT_BINARY_DIR}/companion-fixture")

add_executable(compositor_texture_test compositor_texture_test.cpp)
target_compile_options(compositor_texture_test PRIVATE -UNDEBUG)
target_link_libraries(compositor_texture_test PRIVATE SDL2::SDL2)
add_test(NAME compositor_texture COMMAND compositor_texture_test)
