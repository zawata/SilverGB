#pragma once

#include <functional>
#include <memory>
#include <wx/event.h>

#include "common/core.hpp"

#include "models/emulator_model.hpp"
#include "views/debug/debug_frame.hpp"

namespace Silver::Presenters::Debug {

    struct DebugControlHooks {
        std::function<void()> onContinue;
        std::function<void()> onPause;
    };

    class DebugPresenter: public wxEvtHandler {
    public:
        DebugPresenter(
                std::shared_ptr<Silver::IEmulatorCore> core, Silver::Models::DeviceKind kind,
                DebugControlHooks hooks);
        ~DebugPresenter() override;

        void show();
        void showTab(Silver::Views::Debug::DebugTab tab);
        void update();

        [[nodiscard]] bool isVisible() const;

        // Called when a new ROM is loaded; points the debug window at the new core.
        void setCore(std::shared_ptr<Silver::IEmulatorCore> core, Silver::Models::DeviceKind kind);

    private:
        void onContinue(wxCommandEvent& event);
        void onStep(wxCommandEvent& event);
        void onPause(wxCommandEvent& event);
        void onGoToPC(wxCommandEvent& event);

        // Address-space size is derived from device kind until the core interface
        // exposes it directly (plan Part 8 ask #3).
        void refreshAddressSpace();

        std::shared_ptr<Silver::IEmulatorCore> core_;
        Silver::Models::DeviceKind             device_kind_ = Silver::Models::DeviceKind::None;
        Silver::Views::Debug::DebugFrame      *view_;

        DebugControlHooks hooks_;

        uint32_t addrSpaceSize_ = 0x10000;
        uint32_t memBaseAddr_   = 0;
        uint32_t memWindowSize_ = 0x1000; // 4 KiB default window

        Silver::Views::Debug::DebugTab currentTab_ = Silver::Views::Debug::DebugTab::CPU;
    };

} // namespace Silver::Presenters::Debug
