#pragma once

#include <wx/panel.h>
#include <wx/listctrl.h>
#include <wx/sizer.h>
#include <vector>
#include <string>
#include <cstdint>
#include "common/core.hpp"

namespace Silver::Views::Debug {

    class IORegistryPanel : public wxPanel {
    public:
        explicit IORegistryPanel(wxWindow* parent);
        ~IORegistryPanel() override = default;

        void setEntries(const std::vector<Silver::IORegisterEntry>& entries);

    private:
        class VirtualIOList : public wxListCtrl {
        public:
            explicit VirtualIOList(wxWindow* parent);
            void setEntries(const std::vector<Silver::IORegisterEntry>& entries);
            [[nodiscard]] wxString OnGetItemText(long item, long column) const override;
        private:
            std::vector<Silver::IORegisterEntry> entries_;
        };

        VirtualIOList* listCtrl_;
    };

} // namespace Silver::Views::Debug
