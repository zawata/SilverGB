#include "main_presenter.hpp"

#include <wx/filedlg.h>
#include <wx/msgdlg.h>

#include "settings_presenter.hpp"
#include "utils/rom_loader.hpp"

namespace Silver::Presenters {

    MainPresenter::MainPresenter() :
        model_(std::make_unique<Models::AppModel>()),
        view_(new Views::MainView()),
        frameTimer_() {
        model_->loadSettings();

        model_->emulator.setBiosPaths(
                model_->settings.gb_bios_path, model_->settings.cgb_bios_path, model_->settings.gba_bios_path);
        model_->emulator.setGbModeOverride(model_->settings.device);

        // Apply Audio Device from Settings
        if(auto audioManager = model_->emulator.audioManager()) {
            std::string deviceName = model_->settings.audio_device;
            if(!deviceName.empty()) {
                auto devices = audioManager->get_audio_devices();
                for(const auto &dev : devices) {
                    if(dev.name == deviceName) {
                        audioManager->set_audio_device(dev);
                        break;
                    }
                }
            }

            // Apply Volume
            audioManager->set_volume(model_->settings.audio_volume);
        }

        emulatorSub_ = model_->emulator.bindScoped([this](const Models::EmulatorEvent &e) {
            if(e.type == Models::EmulatorEventType::RomLoaded || e.type == Models::EmulatorEventType::Reset) {
                syncEmulatorCanvasSize();
            }
            updateView();
        });

        bindEvents();
        refreshPlacementStrategy();
        view_->updateRecentFilesMenu(model_->settings.recent_files);
        updateView();
    }

    void MainPresenter::bindEvents() {
        // Connect view events to this presenter using Bind
        view_->Bind(wxEVT_MENU, &MainPresenter::onMenuOpen, this, Views::MainView::ID_MENU_OPEN);
        view_->Bind(wxEVT_MENU, &MainPresenter::onMenuExit, this, Views::MainView::ID_MENU_EXIT);
        view_->Bind(wxEVT_MENU, &MainPresenter::onMenuAbout, this, Views::MainView::ID_MENU_ABOUT);
        view_->Bind(wxEVT_MENU, &MainPresenter::onMenuSettings, this, Views::MainView::ID_MENU_SETTINGS);

        view_->Bind(wxEVT_MENU, &MainPresenter::onEmulatorPlay, this, Views::MainView::ID_EMULATOR_PLAY);
        view_->Bind(wxEVT_MENU, &MainPresenter::onEmulatorPause, this, Views::MainView::ID_EMULATOR_PAUSE);
        view_->Bind(wxEVT_MENU, &MainPresenter::onEmulatorReset, this, Views::MainView::ID_EMULATOR_RESET);

        view_->Bind(wxEVT_MENU, &MainPresenter::onDebugShow, this, Views::MainView::ID_DEBUG_SHOW);
        view_->Bind(wxEVT_MENU, &MainPresenter::onDebugMemory, this, Views::MainView::ID_DEBUG_MEMORY);
        view_->Bind(wxEVT_MENU, &MainPresenter::onDebugRegisters, this, Views::MainView::ID_DEBUG_REGISTERS);
        view_->Bind(wxEVT_MENU, &MainPresenter::onDebugDisassembler, this, Views::MainView::ID_DEBUG_DISASSEMBLER);

        view_->Bind(wxEVT_MENU, &MainPresenter::onViewFullscreen, this, Views::MainView::ID_VIEW_FULLSCREEN);
        view_->Bind(
                wxEVT_MENU,
                &MainPresenter::onViewScale,
                this,
                Views::MainView::ID_VIEW_SCALE_1X,
                Views::MainView::ID_VIEW_SCALE_4X);

        view_->Bind(
                wxEVT_MENU,
                &MainPresenter::onRecentFile,
                this,
                Views::MainView::ID_MENU_RECENT_0,
                Views::MainView::ID_MENU_RECENT_9);

        view_->Bind(wxEVT_KEY_DOWN, &MainPresenter::onKeyDown, this);
        view_->Bind(wxEVT_KEY_UP, &MainPresenter::onKeyUp, this);

        view_->Bind(wxEVT_IDLE, &MainPresenter::onIdle, this);
    }

    void MainPresenter::updateView() {
        // Update status bar
        view_->setStatusState(model_->emulator.stateText());
        view_->setStatusFps(model_->emulator.fps());

        // Update emulator display if frame buffer has data
        const auto &frameBuffer = model_->emulator.frameBuffer();
        if(!frameBuffer.empty()) {
            view_->updateEmulatorDisplay(frameBuffer.data(), frameBuffer.size());
        }
    }

    void MainPresenter::show() { view_->Show(true); }

    // ===== Event Handlers =====

    void MainPresenter::onMenuOpen(wxCommandEvent &event) {
        wxFileDialog dialog(
                view_,
                "Open ROM",
                "",
                "",
                "Game Boy ROMs (*.gb;*.gbc;*.gba)|*.gb;*.gbc;*.gba|All files (*.*)|*.*",
                wxFD_OPEN | wxFD_FILE_MUST_EXIST);

        if(dialog.ShowModal() == wxID_OK) {
            std::string path = dialog.GetPath().ToStdString();
            std::string error;
            auto        romData = Silver::utils::RomLoader::loadRomFile(path, &error);

            if(romData.empty()) {
                wxMessageBox("Failed to load ROM: " + error, "Error", wxOK | wxICON_ERROR, view_);
                return;
            }

            if(!model_->emulator.loadRom(path, std::move(romData))) {
                wxMessageBox("Failed to initialize emulator with ROM", "Error", wxOK | wxICON_ERROR, view_);
                return;
            }

            if(debugPresenter_) {
                debugPresenter_->setCore(model_->emulator.core(), model_->emulator.currentDeviceKind());
            }

            model_->settings.addRecentFile(path);
            view_->updateRecentFilesMenu(model_->settings.recent_files);
        }
    }

    void MainPresenter::onMenuExit(wxCommandEvent &event) {
        model_->saveSettings();

        view_->Close(true);
    }

    void MainPresenter::onMenuAbout(wxCommandEvent &event) {
        wxMessageBox(
                "Silver Emulator\n\nA Game Boy / Game Boy Color / Game Boy Advance emulator",
                "About Silver Emulator",
                wxOK | wxICON_INFORMATION,
                view_);
    }

    void MainPresenter::onMenuSettings(wxCommandEvent &event) {
        bool wasRunning = model_->emulator.isRunning() && !model_->emulator.isPaused();
        if(wasRunning) {
            model_->emulator.pause();
        }

        // Create settings presenter with reference to our app model
        SettingsPresenter settingsPresenter(*model_, view_);

        // Show modal dialog
        if(settingsPresenter.showModal() == wxID_OK) {
            // SettingsPresenter has already pushed the new BIOS paths to emulator.
            refreshPlacementStrategy();
            updateView();
        }

        if(wasRunning) {
            model_->emulator.resume();
        }
    }

    void MainPresenter::onEmulatorPlay(wxCommandEvent &event) {
        if(!model_->emulator.isRomLoaded()) {
            return;
        }

        if(model_->emulator.isPaused()) {
            model_->emulator.resume();
        } else {
            model_->emulator.start();
        }

        frameTimer_.reset();
    }

    void MainPresenter::onEmulatorPause(wxCommandEvent &event) {
        if(model_->emulator.isRunning()) {
            model_->emulator.pause();
        }
    }

    void MainPresenter::onEmulatorReset(wxCommandEvent &event) {
        if(model_->emulator.isRomLoaded()) {
            model_->emulator.reset();
            if(debugPresenter_) {
                debugPresenter_->setCore(model_->emulator.core(), model_->emulator.currentDeviceKind());
            }
        }
    }

    void MainPresenter::ensureDebugPresenter() {
        if(debugPresenter_) {
            return;
        }
        Debug::DebugControlHooks hooks;
        hooks.onContinue = [this] {
            wxCommandEvent e(wxEVT_MENU, Views::MainView::ID_EMULATOR_PLAY);
            onEmulatorPlay(e);
        };
        hooks.onPause = [this] {
            wxCommandEvent e(wxEVT_MENU, Views::MainView::ID_EMULATOR_PAUSE);
            onEmulatorPause(e);
        };
        debugPresenter_ = std::make_unique<Debug::DebugPresenter>(
                model_->emulator.core(), model_->emulator.currentDeviceKind(), std::move(hooks));
    }

    void MainPresenter::onDebugShow(wxCommandEvent &event) {
        ensureDebugPresenter();
        debugPresenter_->show();
    }

    void MainPresenter::onDebugMemory(wxCommandEvent &event) {
        ensureDebugPresenter();
        debugPresenter_->showTab(Views::Debug::DebugTab::Memory);
    }

    void MainPresenter::onDebugRegisters(wxCommandEvent &event) {
        ensureDebugPresenter();
        debugPresenter_->showTab(Views::Debug::DebugTab::CPU);
    }

    void MainPresenter::onDebugDisassembler(wxCommandEvent &event) {
        ensureDebugPresenter();
        debugPresenter_->showTab(Views::Debug::DebugTab::CPU);
    }

    void MainPresenter::onViewFullscreen(wxCommandEvent &event) { view_->ShowFullScreen(!view_->IsFullScreen()); }

    void MainPresenter::onRecentFile(wxCommandEvent &event) {
        int index = event.GetId() - Views::MainView::ID_MENU_RECENT_0;
        if(index >= 0 && index < model_->settings.recent_files.size()) {
            std::string path = model_->settings.recent_files[index];
            std::string error;
            auto        romData = Silver::utils::RomLoader::loadRomFile(path, &error);

            if(romData.empty()) {
                wxMessageBox("Failed to load ROM: " + error, "Error", wxOK | wxICON_ERROR, view_);
                return;
            }

            if(!model_->emulator.loadRom(path, std::move(romData))) {
                wxMessageBox("Failed to initialize emulator with ROM", "Error", wxOK | wxICON_ERROR, view_);
                return;
            }

            if(debugPresenter_) {
                debugPresenter_->setCore(model_->emulator.core(), model_->emulator.currentDeviceKind());
            }

            model_->settings.addRecentFile(path);
            view_->updateRecentFilesMenu(model_->settings.recent_files);
        }
    }

    void MainPresenter::onViewScale(wxCommandEvent &event) {
        int   id                       = event.GetId();
        float scale                    = static_cast<float>(id - Views::MainView::ID_VIEW_SCALE_1X + 1);

        model_->settings.display_scale = scale;
        model_->settings.placement     = PlacementStrategy::Static;

        refreshPlacementStrategy();
    }

    void MainPresenter::onKeyDown(wxKeyEvent &event) {
        auto input = Input::makeKeyboardInput(event.GetKeyCode());
        model_->inputManager->sendInput(input, true);
        event.Skip();
    }

    void MainPresenter::onKeyUp(wxKeyEvent &event) {
        auto input = Input::makeKeyboardInput(event.GetKeyCode());
        model_->inputManager->sendInput(input, false);
        event.Skip();
    }

    void MainPresenter::onIdle(wxIdleEvent &event) {
        auto idleTimeStart = std::chrono::steady_clock::now();

        if(idleTimeStart - lastIdleTime_ >= std::chrono::milliseconds(16)) {
            LogWarn("MainPresenter")
                    << "Idle handler took too long to start: "
                    << std::chrono::duration_cast<std::chrono::milliseconds>(idleTimeStart - lastIdleTime_).count()
                    << " ms since last call";
        }

        lastIdleTime_ = idleTimeStart;

        if(model_->gamepadManager) {
            model_->gamepadManager->updateGamepads(model_->inputManager);
        }

        if(model_->emulator.isRunning() && !model_->emulator.isPaused()) {
            int framesToRun = frameTimer_.tryAdvance();
            for(int i = 0; i < framesToRun; ++i) {
                Silver::JoypadState joyState {};
                model_->inputManager->getButtonStates(joyState);

                model_->emulator.core()->set_input_state(joyState);
                model_->emulator.update();
            }

            if(framesToRun > 0) {
                if(debugPresenter_ && debugPresenter_->isVisible()) {
                    debugPresenter_->update();
                }

                const auto &frameBuffer = model_->emulator.frameBuffer();
                if(!frameBuffer.empty()) {
                    view_->updateEmulatorDisplay(frameBuffer.data(), frameBuffer.size());
                }

                view_->setStatusFps(frameTimer_.fps());
            }
            event.RequestMore();
        } else {
            // Update debug view even when paused
            if(debugPresenter_ && debugPresenter_->isVisible()) {
                debugPresenter_->update();
            }

            // When not running, we still request more to keep gamepad updates responsive,
            // but we could technically throttle this.
            event.RequestMore();
        }

        auto idleTimeEnd = std::chrono::steady_clock::now();
        auto idleDuration = std::chrono::duration_cast<std::chrono::milliseconds>(idleTimeEnd - idleTimeStart).count();
        if(idleDuration > 16) {
            LogWarn("MainPresenter") << "Idle handler took too long to process: " << idleDuration << " ms";
        }
    }

    void MainPresenter::refreshPlacementStrategy() {
        using namespace Silver::Views;

        std::unique_ptr<IPlacementStrategy> strategy;
        switch(model_->settings.placement) {
        case PlacementStrategy::Static:
            strategy = std::make_unique<FixedScaleStrategy>(model_->settings.display_scale);
            break;
        case PlacementStrategy::AutoFit: strategy = std::make_unique<FitCenterStrategy>(); break;
        case PlacementStrategy::Stretch: strategy = std::make_unique<StretchStrategy>(); break;
        }

        if(strategy) {
            view_->setPlacementStrategy(std::move(strategy));
        }
    }

    void MainPresenter::syncEmulatorCanvasSize() {
        auto core = model_->emulator.core();
        if(!core) {
            return;
        }
        view_->setEmulatorCoreSize(
                wxSize(static_cast<int>(core->getNativeWidth()), static_cast<int>(core->getNativeHeight())));
    }
} // namespace Silver::Presenters