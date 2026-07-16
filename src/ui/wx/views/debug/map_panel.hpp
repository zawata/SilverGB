#pragma once

#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/combobox.h>
#include <wx/scrolwin.h>
#include <wx/statbmp.h>
#include <vector>
#include <string>

namespace Silver::Views::Debug {

    class MapPanel : public wxPanel {
    public:
        explicit MapPanel(wxWindow* parent);
        ~MapPanel() override = default;

        void setAvailableMaps(const std::vector<std::string>& maps);
        void updateMapDisplay(const wxBitmap& bitmap);

    private:
        wxComboBox* mapSelector_;
        wxScrolledWindow* scrollWindow_;
        wxStaticBitmap* bitmapView_;
    };

} // namespace Silver::Views::Debug
