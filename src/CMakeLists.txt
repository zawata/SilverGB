#includes
include_directories("../res")

#core files
add_subdirectory("./gb_core")
add_subdirectory("./gba_core")
add_subdirectory("./util")

#interfaces
if(BUILD_WX_UI)
    add_subdirectory("./ui/wx")
endif()

if (BUILD_SDL_UI)
    add_subdirectory("./ui/sdl")
endif ()

if (BUILD_IMGUI_UI)
    add_subdirectory("./ui/imgui")
endif ()

if (BUILD_AVALONIA_UI)
    add_subdirectory("./ui/avalonia")
endif ()

#TODO: remove
add_executable(gba_main
        "gba_core/main.cpp")
target_link_libraries(gba_main
        gba_core
        util
        nowide::nowide)
