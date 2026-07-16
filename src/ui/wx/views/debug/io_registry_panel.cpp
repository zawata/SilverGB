#include "io_registry_panel.hpp"

namespace Silver::Views::Debug {

    IORegistryPanel::IORegistryPanel(wxWindow* parent) : wxPanel(parent) {
        auto* sizer = new wxBoxSizer(wxVERTICAL);
        listCtrl_ = new VirtualIOList(this);
        sizer->Add(listCtrl_, 1, wxEXPAND | wxALL, 5);
        SetSizer(sizer);
    }

    void IORegistryPanel::setEntries(const std::vector<Silver::IORegisterEntry>& entries) {
        listCtrl_->setEntries(entries);
    }

    IORegistryPanel::VirtualIOList::VirtualIOList(wxWindow* parent) :
        wxListCtrl(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_VIRTUAL | wxLC_SINGLE_SEL) {
        InsertColumn(0, "Name", wxLIST_FORMAT_LEFT, 150);
        InsertColumn(1, "Address", wxLIST_FORMAT_LEFT, 100);
        InsertColumn(2, "Value (Hex)", wxLIST_FORMAT_LEFT, 100);
        InsertColumn(3, "Value (Dec)", wxLIST_FORMAT_LEFT, 100);
    }

    void IORegistryPanel::VirtualIOList::setEntries(const std::vector<Silver::IORegisterEntry>& entries) {
        entries_ = entries;
        SetItemCount(static_cast<long>(entries_.size()));
        Refresh();
    }

    wxString IORegistryPanel::VirtualIOList::OnGetItemText(long item, long column) const {
        if (item >= entries_.size()) return "";
        const auto& entry = entries_[item];
        switch (column) {
            case 0: return entry.name;
            case 1: return wxString::Format("%08X", entry.addr);
            case 2: {
                wxString format = "%02X";
                if (entry.width == 16) format = "%04X";
                else if (entry.width == 32) format = "%08X";
                return wxString::Format(format, entry.value);
            }
            case 3: return wxString::Format("%u", entry.value);
            default: return "";
        }
    }

} // namespace Silver::Views::Debug
