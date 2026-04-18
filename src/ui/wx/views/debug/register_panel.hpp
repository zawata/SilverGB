#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <wx/listctrl.h>
#include <wx/panel.h>
#include <wx/sizer.h>

#include "common/core.hpp"

namespace Silver::Views::Debug {

    class RegisterPanel: public wxPanel {
    public:
        RegisterPanel(wxWindow *parent);
        virtual ~RegisterPanel() = default;

        void updateRegisters(const std::vector<Silver::RegisterEntry> &regs);

    private:
        wxListCtrl *listCtrl_;
    };

} // namespace Silver::Views::Debug
