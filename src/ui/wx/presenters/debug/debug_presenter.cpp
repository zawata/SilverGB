#include "debug_presenter.hpp"

#include <wx/notebook.h>

#include "views/debug/disassembly_panel.hpp"
#include "views/debug/io_registry_panel.hpp"
#include "views/debug/map_panel.hpp"
#include "views/debug/memory_panel.hpp"
#include "views/debug/register_panel.hpp"

namespace Silver::Presenters::Debug {

    DebugPresenter::DebugPresenter(
            std::shared_ptr<Silver::IEmulatorCore> core, Silver::Models::DeviceKind kind, DebugControlHooks hooks) :
        core_(std::move(core)), device_kind_(kind), view_(nullptr), hooks_(std::move(hooks)) {
        refreshAddressSpace();
    }

    DebugPresenter::~DebugPresenter() {
        if(view_) {
            view_->Destroy();
        }
    }

    void DebugPresenter::show() {
        if(!view_) {
            view_ = new Views::Debug::DebugFrame(nullptr);
            view_->Bind(wxEVT_CLOSE_WINDOW, [this](wxCloseEvent &event) {
                view_ = nullptr;
                event.Skip();
            });

            // Bind disassembly buttons
            auto *dissPanel = view_->getDisassemblyPanel();
            dissPanel->Bind(
                    wxEVT_BUTTON, &DebugPresenter::onContinue, this, Views::Debug::DisassemblyPanel::ID_BTN_CONTINUE);
            dissPanel->Bind(wxEVT_BUTTON, &DebugPresenter::onStep, this, Views::Debug::DisassemblyPanel::ID_BTN_STEP);
            dissPanel->Bind(wxEVT_BUTTON, &DebugPresenter::onPause, this, Views::Debug::DisassemblyPanel::ID_BTN_PAUSE);
            dissPanel->Bind(
                    wxEVT_BUTTON, &DebugPresenter::onGoToPC, this, Views::Debug::DisassemblyPanel::ID_BTN_GOTO_PC);

            dissPanel->setAddressSpaceSize(addrSpaceSize_);

            // Set up data provider for disassembly
            dissPanel->setDataProvider([this](uint32_t addr) -> Views::Debug::DisassemblyLine {
                if(!core_) {
                    return Views::Debug::DisassemblyLine {addr, "", "", false, false};
                }

                auto        result = core_->disassemble(addr);

                std::string bytesHex;
                for(int b = 0; b < result.size; ++b) {
                    if(addr + b >= addrSpaceSize_) {
                        break;
                    }
                    bytesHex += wxString::Format("%02X ", core_->readByteRaw(addr + b));
                }

                std::vector<Silver::RegisterEntry> regs;
                core_->getCPURegisters(regs);
                bool isPC = false;
                for(const auto &r : regs) {
                    if(r.name == "PC" && r.value == addr) {
                        isPC = true;
                    }
                }

                // TODO(core): breakpoint API is u16-only today (see plan Part 8 ask #2).
                // Report as not-a-breakpoint until the interface widens to u32.
                return Views::Debug::DisassemblyLine {addr, bytesHex, result.text, false, isPC};
            });

            // Memory panel: user types an address, we recenter memBaseAddr_.
            view_->getMemoryPanel()->setAddressHandler([this](uint32_t addr) {
                // Align down to row boundary (16 bytes) and clamp.
                memBaseAddr_ = addr & ~uint32_t(0xF);
                if(memWindowSize_ > addrSpaceSize_) {
                    memBaseAddr_ = 0;
                } else if(memBaseAddr_ > addrSpaceSize_ - memWindowSize_) {
                    memBaseAddr_ = addrSpaceSize_ - memWindowSize_;
                }
                update();
            });

            // Track the active tab so update() only refreshes visible panels.
            view_->getNotebook()->Bind(wxEVT_NOTEBOOK_PAGE_CHANGED, [this](wxBookCtrlEvent& event) {
                currentTab_ = static_cast<Views::Debug::DebugTab>(event.GetSelection());
                update();
                event.Skip();
            });

            // Initial one-time setup
            if(core_) {
                view_->getMapPanel()->setAvailableMaps(core_->getAvailableMaps());
            }
        }
        view_->Show();
        view_->Raise();
        currentTab_ = static_cast<Views::Debug::DebugTab>(view_->getNotebook()->GetSelection());
        update();
    }

    void DebugPresenter::showTab(Silver::Views::Debug::DebugTab tab) {
        show();
        if(view_) {
            view_->selectTab(tab);
        }
    }

    void DebugPresenter::update() {
        if(!(view_ && view_->IsShown() && core_)) {
            return;
        }

        switch(currentTab_) {
        case Views::Debug::DebugTab::CPU: {
            std::vector<Silver::RegisterEntry> coreRegs;
            core_->getCPURegisters(coreRegs);
            view_->getRegisterPanel()->updateRegisters(coreRegs);

            uint32_t pc = 0;
            for(const auto &reg : coreRegs) {
                if(reg.name == "PC") {
                    pc = reg.value;
                }
            }

            auto *dissPanel = view_->getDisassemblyPanel();
            if(dissPanel->getFollowPC()) {
                dissPanel->scrollToAddress(pc);
            }
            dissPanel->updateView();
            break;
        }
        case Views::Debug::DebugTab::Memory: {
            std::vector<uint8_t> memSample(memWindowSize_);
            for(uint32_t i = 0; i < memWindowSize_; ++i) {
                uint32_t a   = memBaseAddr_ + i;
                memSample[i] = (a < addrSpaceSize_) ? core_->readByteRaw(a) : 0;
            }
            view_->getMemoryPanel()->setData(memSample.data(), memSample.size(), memBaseAddr_);
            break;
        }
        case Views::Debug::DebugTab::IO: {
            std::vector<Silver::IORegisterEntry> coreIO;
            core_->getIORegisters(coreIO);
            view_->getIORegistryPanel()->setEntries(coreIO);
            break;
        }
        case Views::Debug::DebugTab::Graphics:
        case Views::Debug::DebugTab::Maps:
            // No per-frame refresh wired yet.
            break;
        }
    }

    bool DebugPresenter::isVisible() const { return view_ && view_->IsShown(); }

    void DebugPresenter::setCore(std::shared_ptr<Silver::IEmulatorCore> core, Silver::Models::DeviceKind kind) {
        core_        = std::move(core);
        device_kind_ = kind;
        refreshAddressSpace();
        memBaseAddr_ = 0;
        if(view_) {
            view_->getDisassemblyPanel()->setAddressSpaceSize(addrSpaceSize_);
            if(core_) {
                view_->getMapPanel()->setAvailableMaps(core_->getAvailableMaps());
            }
            update();
        }
    }

    void DebugPresenter::refreshAddressSpace() {
        addrSpaceSize_ = (device_kind_ == Silver::Models::DeviceKind::GBA) ? 0x10000000u : 0x10000u;
    }

    // NOLINTNEXTLINE(readability-make-member-function-const) — wxEvtHandler::Bind needs a non-const handler.
    void DebugPresenter::onContinue(wxCommandEvent &) {
        if(hooks_.onContinue) {
            hooks_.onContinue();
        }
    }

    void DebugPresenter::onStep(wxCommandEvent &) {
        if(core_) {
            core_->tick_instr();
            update();
        }
    }

    // NOLINTNEXTLINE(readability-make-member-function-const) — wxEvtHandler::Bind needs a non-const handler.
    void DebugPresenter::onPause(wxCommandEvent &) {
        if(hooks_.onPause) {
            hooks_.onPause();
        }
    }

    void DebugPresenter::onGoToPC(wxCommandEvent &) {
        if(!core_) {
            return;
        }
        std::vector<Silver::RegisterEntry> coreRegs;
        core_->getCPURegisters(coreRegs);
        for(const auto &reg : coreRegs) {
            if(reg.name == "PC") {
                view_->getDisassemblyPanel()->scrollToAddress(reg.value);
            }
        }
        view_->getDisassemblyPanel()->setFollowPC(true);
        update();
    }

} // namespace Silver::Presenters::Debug
