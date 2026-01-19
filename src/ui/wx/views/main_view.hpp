#pragma once

#include <cstdint>
#include <memory>
#include <wx/frame.h>
#include <wx/statusbr.h>
#include <wx/wx.h>

#include "placement_strategies.hpp"

namespace Silver::Views {

    class EmulatorView;

    /// Main window view - passive UI component
    /// Contains NO business logic, only presentation
    class MainView: public wxFrame {
    public:
        MainView();
        virtual ~MainView() = default;

        // Presentation methods (called by Presenter)
        void setStatusState(const wxString &text);
        void setStatusFps(float fps);
        void updateEmulatorDisplay(const uint8_t *pixels, size_t length);
        void clearEmulatorDisplay();
        void setPlacementStrategy(std::unique_ptr<IPlacementStrategy> strategy);

        // Menu item IDs (public for event binding)
        enum MenuIds {
            ID_MENU_OPEN           = wxID_HIGHEST + 1001,
            ID_MENU_EXIT           = wxID_EXIT,
            ID_MENU_ABOUT          = wxID_ABOUT,
            ID_MENU_SETTINGS       = wxID_HIGHEST + 1004,

            ID_EMULATOR_PLAY       = wxID_HIGHEST + 2001,
            ID_EMULATOR_PAUSE      = wxID_HIGHEST + 2002,
            ID_EMULATOR_RESET      = wxID_HIGHEST + 2003,
            ID_EMULATOR_STEP_FRAME = wxID_HIGHEST + 2004,

            ID_DEBUG_MEMORY        = wxID_HIGHEST + 3001,
            ID_DEBUG_REGISTERS     = wxID_HIGHEST + 3002,
            ID_DEBUG_DISASSEMBLER  = wxID_HIGHEST + 3003,

            ID_VIEW_FULLSCREEN     = wxID_HIGHEST + 4001,
            ID_VIEW_SCALE_1X       = wxID_HIGHEST + 4002,
            ID_VIEW_SCALE_2X       = wxID_HIGHEST + 4003,
            ID_VIEW_SCALE_3X       = wxID_HIGHEST + 4004,
            ID_VIEW_SCALE_4X       = wxID_HIGHEST + 4005,
        };

    private:
        void          createMenuBar();
        void          createStatusBar();
        void          createMainPanel();
        void          onClose(wxCloseEvent &event);

        wxStatusBar  *statusBar_;
        wxPanel      *mainPanel_;
        EmulatorView *emulatorView_;
    };

} // namespace Silver::Views
