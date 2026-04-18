add_library(gba_core
        "cart.cpp"
        "core.cpp"
        "cpu.cpp"
        "io.cpp"
        "arm_instruction.cpp")

        
# Enable Position Independent Code for linking into shared libraries
set_target_properties(gba_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_include_directories(gba_core
        PRIVATE "."
        PUBLIC "../")

if (BUILD_WITH_ASAN)
    target_compile_options(gba_core
            PUBLIC "-fsanitize=address"
            PUBLIC "-fno-omit-frame-pointer")
    target_link_options(gba_core
            PUBLIC "-fsanitize=address")
endif ()

target_compile_options(gba_core
        PRIVATE "-O1")

target_link_libraries(gba_core
        PUBLIC nowide::nowide)

