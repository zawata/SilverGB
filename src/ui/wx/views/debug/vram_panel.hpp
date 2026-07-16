#pragma once

#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/scrolwin.h>
#include <wx/bitmap.h>
#include <wx/statbmp.h>
#include <vector>
#include <cstdint>

namespace Silver::Views::Debug {

    class VRAMPanel : public wxPanel {
    public:
        explicit VRAMPanel(wxWindow* parent);
        ~VRAMPanel() override = default;

        // Simplified for now: just a bitmap display
        void updateTiles(const wxBitmap& bitmap);

    private:
        wxScrolledWindow* scrollWindow_;
        wxStaticBitmap* bitmapView_;
    };

} // namespace Silver::Views::Debug
