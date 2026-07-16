#pragma once

#include <wx/panel.h>
#include <wx/listctrl.h>
#include <wx/sizer.h>
#include <wx/textctrl.h>
#include <wx/combobox.h>
#include <vector>
#include <cstdint>
#include <functional>

namespace Silver::Views::Debug {

    class MemoryPanel : public wxPanel {
    public:
        using AddressHandler = std::function<void(uint32_t)>;

        explicit MemoryPanel(wxWindow* parent);
        ~MemoryPanel() override = default;

        void setData(const uint8_t* data, uint32_t size, uint32_t baseAddress = 0);

        // Called when the user enters an address in the "Go to Address" box.
        void setAddressHandler(AddressHandler handler);

    private:
        class VirtualMemoryList : public wxListCtrl {
        public:
            explicit VirtualMemoryList(wxWindow* parent);
            void setData(const uint8_t* data, uint32_t size, uint32_t baseAddress);
            [[nodiscard]] wxString OnGetItemText(long item, long column) const override;

        private:
            const uint8_t* data_ = nullptr;
            uint32_t size_ = 0;
            uint32_t baseAddress_ = 0;
        };

        VirtualMemoryList* listCtrl_;
        wxComboBox* addrInput_;
        AddressHandler addrHandler_;
    };

} // namespace Silver::Views::Debug
