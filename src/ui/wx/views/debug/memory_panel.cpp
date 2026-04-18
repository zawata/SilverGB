#include "memory_panel.hpp"
#include <wx/stattext.h>

namespace Silver::Views::Debug {

    MemoryPanel::MemoryPanel(wxWindow* parent) : wxPanel(parent) {
        auto* mainSizer = new wxBoxSizer(wxVERTICAL);

        // Navigation bar
        auto* navSizer = new wxBoxSizer(wxHORIZONTAL);
        navSizer->Add(new wxStaticText(this, wxID_ANY, "Go to Address:"), 0, wxALIGN_CENTER_VERTICAL | wxALL, 5);
        addrInput_ = new wxComboBox(this, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0, nullptr, wxTE_PROCESS_ENTER);
        navSizer->Add(addrInput_, 1, wxEXPAND | wxALL, 5);
        mainSizer->Add(navSizer, 0, wxEXPAND);

        // Virtual List
        listCtrl_ = new VirtualMemoryList(this);
        mainSizer->Add(listCtrl_, 1, wxEXPAND | wxALL, 5);

        SetSizer(mainSizer);

        addrInput_->Bind(wxEVT_TEXT_ENTER, [this](wxCommandEvent& event) {
            if (!addrHandler_) return;
            std::string raw = addrInput_->GetValue().ToStdString();
            if (raw.empty()) return;
            if (raw.rfind("0x", 0) == 0 || raw.rfind("0X", 0) == 0) raw = raw.substr(2);
            try {
                uint32_t addr = static_cast<uint32_t>(std::stoul(raw, nullptr, 16));
                addrHandler_(addr);
            } catch (...) {
                // ignore malformed input
            }
        });
    }

    void MemoryPanel::setData(const uint8_t* data, uint32_t size, uint32_t baseAddress) {
        listCtrl_->setData(data, size, baseAddress);
    }

    void MemoryPanel::setAddressHandler(AddressHandler handler) {
        addrHandler_ = std::move(handler);
    }

    MemoryPanel::VirtualMemoryList::VirtualMemoryList(wxWindow* parent) :
        wxListCtrl(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_VIRTUAL | wxLC_SINGLE_SEL) {
        
        InsertColumn(0, "Address", wxLIST_FORMAT_LEFT, 100);
        for (int i = 0; i < 16; ++i) {
            InsertColumn(i + 1, wxString::Format("%X", i), wxLIST_FORMAT_CENTER, 35);
        }
        InsertColumn(17, "ASCII", wxLIST_FORMAT_LEFT, 150);
    }

    void MemoryPanel::VirtualMemoryList::setData(const uint8_t* data, uint32_t size, uint32_t baseAddress) {
        data_ = data;
        size_ = size;
        baseAddress_ = baseAddress;
        
        // Rows = size / 16
        SetItemCount((size + 15) / 16);
        Refresh();
    }

    wxString MemoryPanel::VirtualMemoryList::OnGetItemText(long item, long column) const {
        if (!data_) return "";

        uint32_t rowAddr = item * 16;
        if (column == 0) {
            return wxString::Format("%08X", baseAddress_ + rowAddr);
        } else if (column >= 1 && column <= 16) {
            uint32_t offset = rowAddr + (column - 1);
            if (offset < size_) {
                return wxString::Format("%02X", data_[offset]);
            }
            return "";
        } else if (column == 17) {
            wxString ascii = "";
            for (int i = 0; i < 16; ++i) {
                uint32_t offset = rowAddr + i;
                if (offset < size_) {
                    uint8_t c = data_[offset];
                    if (c >= 32 && c <= 126) ascii += (char)c;
                    else ascii += ".";
                }
            }
            return ascii;
        }
        return "";
    }

} // namespace Silver::Views::Debug
