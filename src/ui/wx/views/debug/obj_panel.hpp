#pragma once

#include <wx/panel.h>
#include <wx/listctrl.h>
#include <wx/sizer.h>
#include <vector>
#include <string>
#include <cstdint>

namespace Silver::Views::Debug {

    struct OAMEntry {
        int index;
        int x;
        int y;
        uint8_t tileIndex;
        uint8_t attributes;
    };

    class OBJPanel : public wxPanel {
    public:
        explicit OBJPanel(wxWindow* parent);
        ~OBJPanel() override = default;

        void setEntries(const std::vector<OAMEntry>& entries);

    private:
        wxListCtrl* listCtrl_;
    };

} // namespace Silver::Views::Debug
