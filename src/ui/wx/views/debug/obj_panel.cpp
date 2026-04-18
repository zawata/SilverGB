#include "obj_panel.hpp"

namespace Silver::Views::Debug {

    OBJPanel::OBJPanel(wxWindow* parent) : wxPanel(parent) {
        auto* sizer = new wxBoxSizer(wxVERTICAL);
        listCtrl_ = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
        
        listCtrl_->InsertColumn(0, "Idx", wxLIST_FORMAT_LEFT, 40);
        listCtrl_->InsertColumn(1, "X", wxLIST_FORMAT_LEFT, 40);
        listCtrl_->InsertColumn(2, "Y", wxLIST_FORMAT_LEFT, 40);
        listCtrl_->InsertColumn(3, "Tile", wxLIST_FORMAT_LEFT, 50);
        listCtrl_->InsertColumn(4, "Attrs", wxLIST_FORMAT_LEFT, 60);

        sizer->Add(listCtrl_, 1, wxEXPAND | wxALL, 5);
        SetSizer(sizer);
    }

    void OBJPanel::setEntries(const std::vector<OAMEntry>& entries) {
        listCtrl_->DeleteAllItems();
        for (const auto& entry : entries) {
            long item = listCtrl_->InsertItem(listCtrl_->GetItemCount(), wxString::Format("%d", entry.index));
            listCtrl_->SetItem(item, 1, wxString::Format("%d", entry.x));
            listCtrl_->SetItem(item, 2, wxString::Format("%d", entry.y));
            listCtrl_->SetItem(item, 3, wxString::Format("%02X", entry.tileIndex));
            listCtrl_->SetItem(item, 4, wxString::Format("%02X", entry.attributes));
        }
    }

} // namespace Silver::Views::Debug
