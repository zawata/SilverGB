#include "main_view.hpp"

#include <wx/app.h>
#include <wx/filename.h>
#include <wx/menu.h>
#include <wx/sizer.h>

#include "emulator_view.hpp"

namespace Silver::Views {

    MainView::MainView() :
        wxFrame(nullptr, wxID_ANY, "Silver Emulator", wxDefaultPosition, wxSize(800, 600)),
        statusBar_(nullptr),
        mainPanel_(nullptr),
        emulatorView_(nullptr),
        recentFilesMenu_(nullptr) {
        createMenuBar();
        createStatusBar();
        createMainPanel();

        // Bind close event to ensure proper shutdown
        Bind(wxEVT_CLOSE_WINDOW, &MainView::onClose, this);

        Center();
    }

    void MainView::createMenuBar() {
        auto *menuBar  = new wxMenuBar();

        // File menu
        auto    *fileMenu = new wxMenu();
        fileMenu->Append(ID_MENU_OPEN, "&Open ROM\tCtrl+O", "Open a ROM file");

        recentFilesMenu_ = new wxMenu();
        fileMenu->AppendSubMenu(recentFilesMenu_, "Open &Recent");

        fileMenu->AppendSeparator();
        fileMenu->Append(ID_MENU_EXIT, "E&xit\tAlt+F4", "Exit the application");
        menuBar->Append(fileMenu, "&File");

        // Emulator menu
        auto *emuMenu = new wxMenu();
        emuMenu->Append(ID_EMULATOR_PLAY, "&Play\tSpace", "Start emulation");
        emuMenu->Append(ID_EMULATOR_PAUSE, "&Pause\tP", "Pause emulation");
        emuMenu->Append(ID_EMULATOR_RESET, "&Reset\tCtrl+R", "Reset emulator");
        emuMenu->AppendSeparator();
        emuMenu->Append(ID_MENU_SETTINGS, "&Settings", "Open settings");
        menuBar->Append(emuMenu, "&Emulator");

        // Debug menu
        auto *debugMenu = new wxMenu();
        debugMenu->Append(ID_DEBUG_SHOW, "&Show Debugger\tCtrl+D", "Open the debugger window");
        debugMenu->AppendSeparator();
        debugMenu->Append(ID_DEBUG_MEMORY, "&Memory Viewer", "Show memory viewer");
        debugMenu->Append(ID_DEBUG_REGISTERS, "&Registers", "Show register viewer");
        debugMenu->Append(ID_DEBUG_DISASSEMBLER, "&Disassembler", "Show disassembler");
        menuBar->Append(debugMenu, "&Debug");

        // View menu
        auto *viewMenu = new wxMenu();
        viewMenu->Append(ID_VIEW_FULLSCREEN, "&Fullscreen\tF11", "Toggle fullscreen");
        auto *scaleMenu = new wxMenu();
        scaleMenu->AppendRadioItem(ID_VIEW_SCALE_1X, "1x", "1x scale");
        scaleMenu->AppendRadioItem(ID_VIEW_SCALE_2X, "2x", "2x scale");
        scaleMenu->AppendRadioItem(ID_VIEW_SCALE_3X, "3x", "3x scale");
        scaleMenu->AppendRadioItem(ID_VIEW_SCALE_4X, "4x", "4x scale");
        scaleMenu->Check(ID_VIEW_SCALE_2X, true);
        viewMenu->AppendSubMenu(scaleMenu, "&Scale");
        menuBar->Append(viewMenu, "&View");

        // Help menu
        auto *helpMenu = new wxMenu();
        helpMenu->Append(ID_MENU_ABOUT, "&About", "About Silver Emulator");
        menuBar->Append(helpMenu, "&Help");

        SetMenuBar(menuBar);
    }

    void MainView::createStatusBar() {
        statusBar_   = CreateStatusBar(2);
        int widths[] = {-1, 100};
        statusBar_->SetStatusWidths(2, widths);
        statusBar_->SetStatusText("Ready", 0);
        statusBar_->SetStatusText("FPS: 0.0", 1);
    }

    void MainView::createMainPanel() {
        mainPanel_    = new wxPanel(this, wxID_ANY);

        // Create emulator view (160x144 for Game Boy resolution)
        emulatorView_ = new EmulatorView(mainPanel_, wxSize(160, 144));

        // Forward key events from emulator view to main frame to ensure MainPresenter receives them
        emulatorView_->Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent &event) {
            event.ResumePropagation(wxEVENT_PROPAGATE_MAX);
            event.Skip();
        });
        emulatorView_->Bind(wxEVT_KEY_UP, [this](wxKeyEvent &event) {
            event.ResumePropagation(wxEVENT_PROPAGATE_MAX);
            event.Skip();
        });

        // Simple layout - emulator view fills the panel
        auto *sizer   = new wxBoxSizer(wxVERTICAL);
        sizer->Add(emulatorView_, 1, wxEXPAND | wxALL, 0);
        mainPanel_->SetSizer(sizer);
    }

    void MainView::setStatusState(const wxString &text) {
        if(statusBar_) {
            statusBar_->SetStatusText(text, 0);
        }
    }

    void MainView::setStatusFps(float fps) {
        if(statusBar_) {
            statusBar_->SetStatusText(wxString::Format("FPS: %.1f", fps), 1);
        }
    }

    void MainView::updateEmulatorDisplay(const uint8_t *pixels, size_t length) {
        if(emulatorView_) {
            emulatorView_->updateFrame(pixels, length);
        }
    }

    void MainView::clearEmulatorDisplay() {
        if(emulatorView_) {
            emulatorView_->clear();
        }
    }

    void MainView::setEmulatorCoreSize(wxSize const &size) {
        if(emulatorView_) {
            emulatorView_->setCoreSize(size);
        }
    }

    void MainView::setPlacementStrategy(std::unique_ptr<IPlacementStrategy> strategy) {
        if(emulatorView_) {
            emulatorView_->setPlacementStrategy(std::move(strategy));
        }
    }

    void MainView::onClose(wxCloseEvent &event) {
        // Close the window and exit the app
        if(event.CanVeto()) {
            event.Skip();
        }
        Destroy();

        // Force the app to exit
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast) — wxTheApp expands to a static_cast.
        if(wxTheApp) {
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast)
            wxTheApp->ExitMainLoop();
        }
    }

    void MainView::updateRecentFilesMenu(const std::vector<std::string> &recentFiles) {
        if(!recentFilesMenu_)
            return;

        // Clear existing items
        while(recentFilesMenu_->GetMenuItemCount() > 0) {
            recentFilesMenu_->Delete(recentFilesMenu_->FindItemByPosition(0));
        }

        if(recentFiles.empty()) {
            recentFilesMenu_->Append(ID_MENU_RECENT_EMPTY, "No Recent Files");
            recentFilesMenu_->Enable(ID_MENU_RECENT_EMPTY, false);
        } else {
            int i = 0;
            for(const auto &file : recentFiles) {
                if(i > 9)
                    break;
                wxFileName fileName(file);
                recentFilesMenu_->Append(ID_MENU_RECENT_0 + i, fileName.GetFullName(), file);
                i++;
            }
        }
    }

} // namespace Silver::Views
