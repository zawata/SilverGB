#include "disassembly_panel.hpp"
#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

#include <utility>

namespace Silver::Views::Debug {

    DisassemblyPanel::DisassemblyPanel(wxWindow* parent) : wxPanel(parent) {
        auto* mainSizer = new wxBoxSizer(wxVERTICAL);
        
        // Toolbar for buttons
        auto* toolSizer = new wxBoxSizer(wxHORIZONTAL);
        toolSizer->Add(new wxButton(this, ID_BTN_CONTINUE, "Continue"), 0, wxALL, 2);
        toolSizer->Add(new wxButton(this, ID_BTN_STEP, "Next Instr"), 0, wxALL, 2);
        toolSizer->Add(new wxButton(this, ID_BTN_PAUSE, "Pause"), 0, wxALL, 2);
        toolSizer->AddSpacer(10);
        toolSizer->Add(new wxButton(this, ID_BTN_GOTO_PC, "Go To PC"), 0, wxALL, 2);
        toolSizer->Add(new wxCheckBox(this, ID_CHK_FOLLOW_PC, "Follow PC"), 0, wxALIGN_CENTER_VERTICAL | wxALL, 5);
        toolSizer->AddSpacer(10);
        toolSizer->Add(new wxStaticText(this, wxID_ANY, "Address:"), 0, wxALIGN_CENTER_VERTICAL | wxALL, 5);
        addrInput_ = new wxTextCtrl(
                this, ID_TXT_GOTO_ADDR, wxEmptyString, wxDefaultPosition, wxSize(100, -1), wxTE_PROCESS_ENTER);
        toolSizer->Add(addrInput_, 0, wxALIGN_CENTER_VERTICAL | wxALL, 2);

        mainSizer->Add(toolSizer, 0, wxEXPAND | wxALL, 2);

        listCtrl_ = new VirtualListCtrl(this);
        mainSizer->Add(listCtrl_, 1, wxEXPAND | wxALL, 5);
        SetSizer(mainSizer);

        // Default follow PC
        dynamic_cast<wxCheckBox*>(FindWindow(ID_CHK_FOLLOW_PC))->SetValue(true);

        // Manual interaction disables Follow PC so the user can browse freely.
        auto disableFollow = [this](wxEvent& event) {
            setFollowPC(false);
            event.Skip();
        };
        listCtrl_->Bind(wxEVT_SCROLLWIN_TOP,       disableFollow);
        listCtrl_->Bind(wxEVT_SCROLLWIN_BOTTOM,    disableFollow);
        listCtrl_->Bind(wxEVT_SCROLLWIN_LINEUP,    disableFollow);
        listCtrl_->Bind(wxEVT_SCROLLWIN_LINEDOWN,  disableFollow);
        listCtrl_->Bind(wxEVT_SCROLLWIN_PAGEUP,    disableFollow);
        listCtrl_->Bind(wxEVT_SCROLLWIN_PAGEDOWN,  disableFollow);
        listCtrl_->Bind(wxEVT_SCROLLWIN_THUMBTRACK, disableFollow);
        listCtrl_->Bind(wxEVT_MOUSEWHEEL,          disableFollow);
        listCtrl_->Bind(wxEVT_LEFT_DOWN,           disableFollow);

        addrInput_->Bind(wxEVT_TEXT_ENTER, [this](wxCommandEvent&) {
            std::string raw = addrInput_->GetValue().ToStdString();
            if (raw.empty()) return;
            if (raw.rfind("0x", 0) == 0 || raw.rfind("0X", 0) == 0) raw = raw.substr(2);
            try {
                auto addr = static_cast<uint32_t>(std::stoul(raw, nullptr, 16));
                setFollowPC(false);
                scrollToAddress(addr);
            } catch (...) {
                // ignore malformed input
            }
        });
    }

    void DisassemblyPanel::setDataProvider(DataProvider provider) {
        listCtrl_->setDataProvider(std::move(provider));
    }

    void DisassemblyPanel::updateView() {
        listCtrl_->Refresh();
    }

    void DisassemblyPanel::scrollToAddress(uint32_t address) {
        // Do NOT use SetItemState(SELECTED|FOCUSED) here: wxListCtrl will keep
        // the selected row on-screen, making manual scrolling impossible while
        // Follow PC is on. The PC row is already highlighted via OnGetItemAttr.
        if (address < listCtrl_->getAddressSpaceSize()) {
            listCtrl_->EnsureVisible(address);
        }
    }

    void DisassemblyPanel::setAddressSpaceSize(uint32_t size) {
        listCtrl_->setAddressSpaceSize(size);
    }

    void DisassemblyPanel::setFollowPC(bool follow) {
        dynamic_cast<wxCheckBox*>(FindWindow(ID_CHK_FOLLOW_PC))->SetValue(follow);
    }

    bool DisassemblyPanel::getFollowPC() const {
        return dynamic_cast<wxCheckBox*>(FindWindow(ID_CHK_FOLLOW_PC))->GetValue();
    }

    DisassemblyPanel::VirtualListCtrl::VirtualListCtrl(wxWindow* parent) :
        wxListCtrl(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_VIRTUAL | wxLC_SINGLE_SEL) {
        
        InsertColumn(0, "BP", wxLIST_FORMAT_CENTER, 30);
        InsertColumn(1, "Address", wxLIST_FORMAT_LEFT, 100);
        InsertColumn(2, "Bytes", wxLIST_FORMAT_LEFT, 120);
        InsertColumn(3, "Mnemonic", wxLIST_FORMAT_LEFT, 250);

        // Subtler highlight color
        currentPCAttr_.SetBackgroundColour(wxColour(225, 235, 255));
        currentPCAttr_.SetTextColour(wxColour(0, 0, 150));
        
        breakpointAttr_.SetTextColour(*wxRED);

        // Default to GB address space; DebugPresenter calls setAddressSpaceSize()
        // once it knows which core is active.
        SetItemCount(addrSpaceSize_);
    }

    void DisassemblyPanel::VirtualListCtrl::setDataProvider(DataProvider provider) {
        provider_ = std::move(provider);
        Refresh();
    }

    void DisassemblyPanel::VirtualListCtrl::setAddressSpaceSize(uint32_t size) {
        addrSpaceSize_ = size;
        SetItemCount(size);
        Refresh();
    }

    wxString DisassemblyPanel::VirtualListCtrl::OnGetItemText(long item, long column) const {
        if (!provider_) return "";
        
        auto line = provider_(static_cast<uint32_t>(item));
        switch (column) {
            case 0: return line.isBreakpoint ? "●" : "";
            case 1: return wxString::Format("%08X", line.address);
            case 2: return line.bytes;
            case 3: return line.mnemonic;
            default: return "";
        }
    }

    wxListItemAttr* DisassemblyPanel::VirtualListCtrl::OnGetItemAttr(long item) const {
        if (!provider_) return nullptr;
        auto line = provider_(static_cast<uint32_t>(item));
        if (line.isCurrentPC) return &currentPCAttr_;
        if (line.isBreakpoint) return &breakpointAttr_;
        return nullptr;
    }

} // namespace Silver::Views::Debug