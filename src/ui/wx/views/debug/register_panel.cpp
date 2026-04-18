#include "register_panel.hpp"

namespace Silver::Views::Debug {

    RegisterPanel::RegisterPanel(wxWindow* parent) : wxPanel(parent) {
        auto* sizer = new wxBoxSizer(wxVERTICAL);
        
        listCtrl_ = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
        listCtrl_->InsertColumn(0, "Register", wxLIST_FORMAT_LEFT, 100);
        listCtrl_->InsertColumn(1, "Value (Hex)", wxLIST_FORMAT_LEFT, 120);
        listCtrl_->InsertColumn(2, "Value (Dec)", wxLIST_FORMAT_LEFT, 120);

        sizer->Add(listCtrl_, 1, wxEXPAND | wxALL, 5);
        SetSizer(sizer);
    }

    void RegisterPanel::updateRegisters(const std::vector<Silver::RegisterEntry>& regs) {
        listCtrl_->DeleteAllItems();
        for (const auto& reg : regs) {
            long itemIndex = listCtrl_->InsertItem(listCtrl_->GetItemCount(), reg.name);
            
            wxString hexFormat = "%02X";
            if (reg.width == 16) hexFormat = "%04X";
            else if (reg.width == 32) hexFormat = "%08X";
            
            listCtrl_->SetItem(itemIndex, 1, wxString::Format(hexFormat, reg.value));
            listCtrl_->SetItem(itemIndex, 2, wxString::Format("%u", reg.value));
        }
    }

} // namespace Silver::Views::Debug
