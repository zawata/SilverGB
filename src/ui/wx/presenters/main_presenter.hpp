#pragma once

#include <chrono>
#include <memory>
#include <wx/event.h>

#include "util/event_emitter.hpp"

#include "models/app_model.hpp"
#include "presenters/debug/debug_presenter.hpp"
#include "utils/frame_timer.hpp"
#include "views/main_view.hpp"

namespace Silver::Presenters {

    /// Main window presenter - mediates between Model and View
    /// Contains all business logic and event handling
    class MainPresenter: public wxEvtHandler {
    public:
        MainPresenter();
        ~MainPresenter() override = default;

        void             show();
        [[nodiscard]] Views::MainView *getView() const { return view_; }

    private:
        void                              bindEvents();
        void                              updateView();

        // Event handlers
        void                              onMenuOpen(wxCommandEvent &event);
        void                              onMenuExit(wxCommandEvent &event);
        void                              onMenuAbout(wxCommandEvent &event);
        void                              onMenuSettings(wxCommandEvent &event);

        void                              onEmulatorPlay(wxCommandEvent &event);
        void                              onEmulatorPause(wxCommandEvent &event);
        void                              onEmulatorReset(wxCommandEvent &event);

        void                              onDebugShow(wxCommandEvent &event);
        void                              onDebugMemory(wxCommandEvent &event);
        void                              onDebugRegisters(wxCommandEvent &event);
        void                              onDebugDisassembler(wxCommandEvent &event);
        void                              ensureDebugPresenter();

        void                              onViewFullscreen(wxCommandEvent &event);
        void                              onViewScale(wxCommandEvent &event);

        void                              onRecentFile(wxCommandEvent &event);

        void                              onKeyDown(wxKeyEvent &event);
        void                              onKeyUp(wxKeyEvent &event);

        void                              onIdle(wxIdleEvent &event);

        void                              refreshPlacementStrategy();
        void                              syncEmulatorCanvasSize();

        std::unique_ptr<Models::AppModel> model_;
        Views::MainView                  *view_; // Owned by wxWidgets

        std::unique_ptr<Debug::DebugPresenter> debugPresenter_;

        utils::FrameTimer                     frameTimer_;
        std::chrono::steady_clock::time_point lastIdleTime_ = std::chrono::steady_clock::now();

        Silver::Util::EventEmitter<Models::EmulatorEvent>::ScopedCallbackId emulatorSub_;
    };

} // namespace Silver::Presenters
