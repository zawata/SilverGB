#pragma once

#include <wx/panel.h>
#include <wx/listctrl.h>
#include <wx/sizer.h>
#include <wx/textctrl.h>
#include <vector>
#include <string>
#include <cstdint>

#include <functional>

namespace Silver::Views::Debug {

    struct DisassemblyLine {
        uint32_t address;
        std::string bytes;
        std::string mnemonic;
        bool isBreakpoint;
        bool isCurrentPC;
    };

    class DisassemblyPanel : public wxPanel {
    public:
        using DataProvider = std::function<DisassemblyLine(uint32_t address)>;

        explicit DisassemblyPanel(wxWindow* parent);
        ~DisassemblyPanel() override = default;

        void setDataProvider(DataProvider provider);
        void updateView(); // Refresh the list
        void scrollToAddress(uint32_t address);

        // Configure the number of addressable items (upper bound, exclusive).
        // GB = 0x10000; GBA uses a much larger value.
        void setAddressSpaceSize(uint32_t size);

        void setFollowPC(bool follow);
        [[nodiscard]] bool getFollowPC() const;

        // UI Event Handlers
        enum {
            ID_BTN_CONTINUE = 100,
            ID_BTN_STEP,
            ID_BTN_PAUSE,
            ID_BTN_GOTO_PC,
            ID_CHK_FOLLOW_PC,
            ID_TXT_GOTO_ADDR
        };

    private:
        class VirtualListCtrl : public wxListCtrl {
        public:
            explicit VirtualListCtrl(wxWindow* parent);
            void setDataProvider(DataProvider provider);
            void setAddressSpaceSize(uint32_t size);
            uint32_t getAddressSpaceSize() const { return addrSpaceSize_; }
            wxString OnGetItemText(long item, long column) const override;
            wxListItemAttr* OnGetItemAttr(long item) const override;

        private:
            DataProvider provider_;
            uint32_t addrSpaceSize_ = 0x10000;
            mutable wxListItemAttr currentPCAttr_;
            mutable wxListItemAttr breakpointAttr_;
        };

        VirtualListCtrl* listCtrl_;
        wxTextCtrl* addrInput_;
    };

} // namespace Silver::Views::Debug
