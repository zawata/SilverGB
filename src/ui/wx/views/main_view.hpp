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
        ~MainView() override = default;

        // Presentation methods (called by Presenter)
        void setStatusState(const wxString &text);
        void setStatusFps(float fps);
        void updateEmulatorDisplay(const uint8_t *pixels, size_t length);
        void clearEmulatorDisplay();
        void setEmulatorCoreSize(wxSize const &size);
        void setPlacementStrategy(std::unique_ptr<IPlacementStrategy> strategy);
        void updateRecentFilesMenu(const std::vector<std::string> &recentFiles);

        // Menu item IDs (public for event binding)
        enum MenuIds {
#define wxID_next() (wxID_HIGHEST + __LINE__)

            ID_MENU_OPEN           = wxID_next(),
            ID_MENU_EXIT           = wxID_EXIT,
            ID_MENU_ABOUT          = wxID_ABOUT,
            ID_MENU_SETTINGS       = wxID_next(),

            ID_MENU_RECENT_EMPTY   = wxID_next(),
            ID_MENU_RECENT_0       = wxID_next(),
            ID_MENU_RECENT_1       = wxID_next(),
            ID_MENU_RECENT_2       = wxID_next(),
            ID_MENU_RECENT_3       = wxID_next(),
            ID_MENU_RECENT_4       = wxID_next(),
            ID_MENU_RECENT_5       = wxID_next(),
            ID_MENU_RECENT_6       = wxID_next(),
            ID_MENU_RECENT_7       = wxID_next(),
            ID_MENU_RECENT_8       = wxID_next(),
            ID_MENU_RECENT_9       = wxID_next(),

            ID_EMULATOR_PLAY       = wxID_next(),
            ID_EMULATOR_PAUSE      = wxID_next(),
            ID_EMULATOR_RESET      = wxID_next(),
            ID_EMULATOR_STEP_FRAME = wxID_next(),

            ID_DEBUG_MEMORY        = wxID_next(),
            ID_DEBUG_REGISTERS     = wxID_next(),
            ID_DEBUG_DISASSEMBLER  = wxID_next(),
            ID_DEBUG_SHOW          = wxID_next(),

            ID_VIEW_FULLSCREEN     = wxID_next(),
            ID_VIEW_SCALE_1X       = wxID_next(),
            ID_VIEW_SCALE_2X       = wxID_next(),
            ID_VIEW_SCALE_3X       = wxID_next(),
            ID_VIEW_SCALE_4X       = wxID_next(),
        };

    private:
        void          createMenuBar();
        void          createStatusBar();
        void          createMainPanel();
        void          onClose(wxCloseEvent &event);

        wxStatusBar  *statusBar_;
        wxPanel      *mainPanel_;
        EmulatorView *emulatorView_;
        wxMenu       *recentFilesMenu_;
    };

} // namespace Silver::Views
