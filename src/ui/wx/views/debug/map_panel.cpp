#include "map_panel.hpp"

namespace Silver::Views::Debug {

    MapPanel::MapPanel(wxWindow* parent) : wxPanel(parent) {
        auto* mainSizer = new wxBoxSizer(wxVERTICAL);
        
        mapSelector_ = new wxComboBox(this, wxID_ANY, "", wxDefaultPosition, wxDefaultSize, 0, nullptr, wxCB_READONLY);
        mainSizer->Add(mapSelector_, 0, wxEXPAND | wxALL, 5);

        scrollWindow_ = new wxScrolledWindow(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxHSCROLL | wxVSCROLL);
        scrollWindow_->SetScrollRate(5, 5);
        bitmapView_ = new wxStaticBitmap(scrollWindow_, wxID_ANY, wxNullBitmap);

        auto* scrollSizer = new wxBoxSizer(wxVERTICAL);
        scrollSizer->Add(bitmapView_, 0, wxALL, 5);
        scrollWindow_->SetSizer(scrollSizer);

        mainSizer->Add(scrollWindow_, 1, wxEXPAND | wxALL, 5);
        SetSizer(mainSizer);
    }

    void MapPanel::setAvailableMaps(const std::vector<std::string>& maps) {
        mapSelector_->Clear();
        for (const auto& map : maps) {
            mapSelector_->Append(map);
        }
        if (mapSelector_->GetCount() > 0) {
            mapSelector_->SetSelection(0);
        }
    }

    void MapPanel::updateMapDisplay(const wxBitmap& bitmap) {
        bitmapView_->SetBitmap(bitmap);
        scrollWindow_->FitInside();
    }

} // namespace Silver::Views::Debug
