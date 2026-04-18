# Model sources
set(MODEL_SOURCES
    models/app_model.cpp
    models/emulator_model.cpp
    models/settings_model.cpp
    models/gb_core_instantiator.cpp
    models/gba_core_instantiator.cpp
)

# Presenter sources
set(PRESENTER_SOURCES
    presenters/main_presenter.cpp
    presenters/settings_presenter.cpp
    presenters/debug/debug_presenter.cpp
)

# View sources
set(VIEW_SOURCES
    views/main_view.cpp
    views/emulator_view.cpp
    views/settings_view.cpp
    views/debug/debug_frame.cpp
    views/debug/disassembly_panel.cpp
    views/debug/register_panel.cpp
    views/debug/memory_panel.cpp
    views/debug/io_registry_panel.cpp
    views/debug/vram_panel.cpp
    views/debug/obj_panel.cpp
    views/debug/map_panel.cpp
)

# Widget sources
set(WIDGET_SOURCES
    widgets/color_palette_widget.cpp
    widgets/gameboy_input_widget.cpp
)

# Utility sources
set(UTIL_SOURCES
    utils/rom_loader.cpp
    ../common/input/manager.cpp
    ../common/input/gamepad_sdlinput.cpp
    ../common/audio/audio_sdlaudio.cpp
)

# Combine all sources
set(WX_UI_SOURCES
    ${MODEL_SOURCES}
    ${PRESENTER_SOURCES}
    ${VIEW_SOURCES}
    ${WIDGET_SOURCES}
    ${UTIL_SOURCES}
    main.cpp
)

add_executable(silvergb_wx ${WX_UI_SOURCES})

set_target_properties(silvergb_wx
        PROPERTIES WIN32_EXECUTABLE $<NOT:$<CONFIG:Debug>>)

set(wxWidgets_EXCLUDE_COMMON_LIBRARIES TRUE)
find_package(wxWidgets REQUIRED core base gl)
find_package(SDL3 CONFIG REQUIRED)

target_include_directories(silvergb_wx
        PRIVATE "."
        PRIVATE ${wxWidgets_INCLUDE_DIRS}
        PRIVATE "../"
        PRIVATE "../common")
target_compile_definitions(silvergb_wx
        PRIVATE ${wxWidgets_DEFINITIONS}
        PRIVATE USE_SDLINPUT)
target_compile_options(silvergb_wx
        PRIVATE ${wxWidgets_CXX_FLAGS})

find_package(nlohmann_json CONFIG REQUIRED)

target_link_libraries(silvergb_wx
        gb_core
        gba_core
        util
        GL
        ${wxWidgets_LIBRARIES}
        SDL3::SDL3
        nlohmann_json::nlohmann_json)

if(WIN32)

    # Dpi Awareness
    target_sources(silvergb_wx
            PRIVATE "resource.rc")
    target_compile_definitions(silvergb_wx
            PRIVATE wxUSE_DPI_AWARE_MANIFEST=1)

    #copy WX DLLs to build directory
    # Cmake apparently doesn't like copying DLLs, only import libs
    # it also refuses to link wxwidgets statically so we have to copy the DLLs manually
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(WXMSW_DLLS
            "${wxWidgets_LIB_DIR}/wxbase314ud_vc14x_x64.dll"
            "${wxWidgets_LIB_DIR}/wxmsw314ud_gl_vc14x_x64.dll"
            "${wxWidgets_LIB_DIR}/wxmsw314ud_core_vc14x_x64.dll")
    else()
        set(WXMSW_DLLS
            "${wxWidgets_LIB_DIR}/wxbase314u_vc14x_x64.dll"
            "${wxWidgets_LIB_DIR}/wxmsw314u_gl_vc14x_x64.dll"
            "${wxWidgets_LIB_DIR}/wxmsw314u_core_vc14x_x64.dll")
    endif()

    # Copy Command
    add_custom_command(TARGET silvergb_wx POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${WXMSW_DLLS}
            $<TARGET_FILE_DIR:silvergb_wx>
        COMMENT "Copying ${WXMSW_DLLS}")
endif()