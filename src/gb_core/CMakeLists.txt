add_library(gb_core
        "apu.cpp"
        "cart.cpp"
        "core.cpp"
        "cpu.cpp"
        "cpu_disassem.cpp"
        "joy.cpp"
        "io.cpp"
        "initial_state.cpp"
        "mem.cpp"
        "ppu.cpp")

# Enable Position Independent Code for linking into shared libraries
set_target_properties(gb_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_include_directories(gb_core
        PRIVATE "."
        PUBLIC "../")

if (BUILD_WITH_ASAN)
    target_compile_options(gb_core
            PUBLIC "-fsanitize=address"
            PUBLIC "-fno-omit-frame-pointer")
    target_link_options(gb_core
            PUBLIC "-fsanitize=address")
endif ()

target_compile_options(gb_core
        PRIVATE "-O1")

target_link_libraries(gb_core
        PUBLIC nowide::nowide)
