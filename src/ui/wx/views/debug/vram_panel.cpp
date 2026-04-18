#include "vram_panel.hpp"
#include <wx/statbmp.h>

namespace Silver::Views::Debug {

    VRAMPanel::VRAMPanel(wxWindow* parent) : wxPanel(parent) {
        auto* sizer = new wxBoxSizer(wxVERTICAL);
        scrollWindow_ = new wxScrolledWindow(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxHSCROLL | wxVSCROLL);
        scrollWindow_->SetScrollRate(5, 5);

        bitmapView_ = new wxStaticBitmap(scrollWindow_, wxID_ANY, wxNullBitmap);
        
        auto* scrollSizer = new wxBoxSizer(wxVERTICAL);
        scrollSizer->Add(bitmapView_, 0, wxALL, 5);
        scrollWindow_->SetSizer(scrollSizer);

        sizer->Add(scrollWindow_, 1, wxEXPAND | wxALL, 5);
        SetSizer(sizer);
    }

    void VRAMPanel::updateTiles(const wxBitmap& bitmap) {
        bitmapView_->SetBitmap(bitmap);
        scrollWindow_->FitInside();
    }

} // namespace Silver::Views::Debug
