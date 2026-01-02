#pragma once

#include <wx/defs.h>

// Event IDs for menu items and controls
// These are used to identify which menu item or control triggered an event

// File menu events
constexpr int ID_MENU_OPEN           = 1001;
constexpr int ID_MENU_EXIT           = 1002;
constexpr int ID_MENU_ABOUT          = 1003;
constexpr int ID_MENU_SETTINGS       = 1004;

// Emulator control events
constexpr int ID_EMULATOR_PLAY       = 2001;
constexpr int ID_EMULATOR_PAUSE      = 2002;
constexpr int ID_EMULATOR_RESET      = 2003;
constexpr int ID_EMULATOR_STEP_FRAME = 2004;
constexpr int ID_EMULATOR_LOAD_ROM   = 2005;

// Debug menu events
constexpr int ID_DEBUG_MEMORY        = 3001;
constexpr int ID_DEBUG_REGISTERS     = 3002;
constexpr int ID_DEBUG_DISASSEMBLER  = 3003;
constexpr int ID_DEBUG_BREAKPOINTS   = 3004;

// View menu events
constexpr int ID_VIEW_FULLSCREEN     = 4001;
constexpr int ID_VIEW_SCALE_1X       = 4002;
constexpr int ID_VIEW_SCALE_2X       = 4003;
constexpr int ID_VIEW_SCALE_3X       = 4004;
constexpr int ID_VIEW_SCALE_4X       = 4005;

enum {
#define wxID_next() (wxID_HIGHEST + __LINE__)

    id_File_LoadROM                   = wxID_next(),
    id_File_Recents_NoRecentFiles     = wxID_next(),

    id_File_Recents_FileIdx0          = wxID_next(),
    id_File_Recents_FileIdx1          = wxID_next(),
    id_File_Recents_FileIdx2          = wxID_next(),
    id_File_Recents_FileIdx3          = wxID_next(),
    id_File_Recents_FileIdx4          = wxID_next(),
    id_File_Recents_FileIdx5          = wxID_next(),
    id_File_Recents_FileIdx6          = wxID_next(),
    id_File_Recents_FileIdx7          = wxID_next(),
    id_File_Recents_FileIdx8          = wxID_next(),
    id_File_Recents_FileIdx9          = wxID_next(),

    id_File_Quit                      = wxID_EXIT,

    id_Emulation_SetBIOS              = wxID_next(),
    id_Emulation_Device_Gameboy       = wxID_next(),
    id_Emulation_Device_Super_Gameboy = wxID_next(),
    id_Emulation_Device_Gameboy_Color = wxID_next(),
    id_Emulation_ExecMode_Normal      = wxID_next(),
    id_Emulation_ExecMode_StepClk     = wxID_next(),
    id_Emulation_ExecMode_StepInstr   = wxID_next(),
    id_Emulation_ExecMode_StepFrame   = wxID_next(),
    id_Emulation_step                 = wxID_next(),

    id_View_DisplayMode_Stretch       = wxID_next(),
    id_View_DisplayMode_Fit           = wxID_next(),
    id_View_DisplayMode_Center        = wxID_next(),
    id_View_Size_1x1                  = wxID_next(),
    id_View_Size_2x2                  = wxID_next(),
    id_View_Size_3x3                  = wxID_next(),
    id_View_Size_4x4                  = wxID_next(),
    id_View_Size_5x5                  = wxID_next(),
    id_View_Size_6x6                  = wxID_next(),
    id_View_Size_7x7                  = wxID_next(),
    id_View_Size_8x8                  = wxID_next(),

    id_Help_About                     = wxID_ABOUT,

#undef wxID_next
};