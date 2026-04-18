#pragma once

#include <functional>
#include <memory>
#include <wx/event.h>

#include "common/core.hpp"

#include "views/debug/debug_frame.hpp"

namespace Silver::Presenters::Debug {

    struct DebugControlHooks {
        std::function<void()> onContinue;
        std::function<void()> onPause;
    };

    class DebugPresenter: public wxEvtHandler {
    public:
        DebugPresenter(std::shared_ptr<Silver::IEmulatorCore> core, DebugControlHooks hooks);
        ~DebugPresenter();

        void show();
        void showTab(Silver::Views::Debug::DebugTab tab);
        void update();

        bool isVisible() const;

        // Called when a new ROM is loaded; points the debug window at the new core.
        void setCore(std::shared_ptr<Silver::IEmulatorCore> core);

    private:
        void onContinue(wxCommandEvent& event);
        void onStep(wxCommandEvent& event);
        void onPause(wxCommandEvent& event);
        void onGoToPC(wxCommandEvent& event);

        // HACK(phase7-step1): until IEmulatorCore exposes getAddressSpaceSize(),
        // sniff the concrete core via getNativeWidth(): GBA = 240, GB = 160.
        // Remove once Part 8 core ask #3 lands.
        void refreshAddressSpace();

        std::shared_ptr<Silver::IEmulatorCore> core_;
        Silver::Views::Debug::DebugFrame      *view_;

        DebugControlHooks hooks_;

        uint32_t addrSpaceSize_ = 0x10000;
        uint32_t memBaseAddr_   = 0;
        uint32_t memWindowSize_ = 0x1000; // 4 KiB default window

        Silver::Views::Debug::DebugTab currentTab_ = Silver::Views::Debug::DebugTab::CPU;
    };

} // namespace Silver::Presenters::Debug
