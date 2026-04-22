#include "settings_view.hpp"

#include <algorithm>
#include <wx/sizer.h>
#include <wx/stattext.h>

namespace Silver::Views {

    SettingsView::SettingsView(wxWindow *parent) :
        wxDialog(
                parent, wxID_ANY, "Settings", wxDefaultPosition, wxSize(500, 500),
                wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER),
        gbBiosPathText_(nullptr),
        gbBiosButton_(nullptr),
        gbBiosCrcLabel_(nullptr),
        cgbBiosPathText_(nullptr),
        cgbBiosButton_(nullptr),
        cgbBiosCrcLabel_(nullptr),
        gbaBiosPathText_(nullptr),
        gbaBiosButton_(nullptr),
        gbaBiosCrcLabel_(nullptr),
        deviceChoice_(nullptr),
        inputPanel_(nullptr),
        inputWidget_(nullptr),
        dpadList_(nullptr),
        actionList_(nullptr),
        inputInstructionLabel_(nullptr),
        recordingHintLabel_(nullptr),
        audioDeviceChoice_(nullptr),
        volumeSlider_(nullptr),
        channel1Check_(nullptr),
        channel2Check_(nullptr),
        channel3Check_(nullptr),
        channel4Check_(nullptr),
        colorProfileChoice_(nullptr),
        customPalettePanel_(nullptr),
        paletteWidget_(nullptr),
        filterChoice_(nullptr),
        placementChoice_(nullptr),
        scaleLabel_(nullptr),
        scaleChoice_(nullptr),
        scalePanel_(nullptr),
        okButton_(nullptr),
        cancelButton_(nullptr),
        applyButton_(nullptr) {
        wxDialog::SetMinSize(wxSize(400, 500));
        wxBoxSizer *mainSizer = new wxBoxSizer(wxVERTICAL);

        // Create notebook with tabs
        notebook_             = new wxNotebook(this, wxID_ANY);
        createSystemTab(notebook_);
        createInputTab(notebook_);
        createAudioTab(notebook_);
        createVideoTab(notebook_);

        mainSizer->Add(notebook_, 1, wxEXPAND | wxALL, 5);

        // Add dialog buttons
        wxSizer *buttonSizer = createButtonSizer();
        mainSizer->Add(buttonSizer, 0, wxEXPAND | wxALL, 5);

        SetSizer(mainSizer);
        Centre();

        // Bind color profile change event
        colorProfileChoice_->Bind(wxEVT_CHOICE, &SettingsView::onColorProfileChanged, this);
    }

    void SettingsView::createSystemTab(wxNotebook *notebook) {
        wxPanel    *panel = new wxPanel(notebook);
        wxBoxSizer *sizer = new wxBoxSizer(wxVERTICAL);

        auto        addBiosRow
                = [panel, sizer](const wxString &labelText, wxTextCtrl *&pathOut, wxButton *&buttonOut,
                                 wxStaticText *&crcOut) {
            auto *label = new wxStaticText(panel, wxID_ANY, labelText);
            sizer->Add(label, 0, wxALL, 5);

            auto *row = new wxBoxSizer(wxHORIZONTAL);
            pathOut   = new wxTextCtrl(panel, wxID_ANY);
            row->Add(pathOut, 1, wxEXPAND | wxALL, 5);

            buttonOut = new wxButton(panel, wxID_ANY, "Browse...");
            row->Add(buttonOut, 0, wxALL, 5);
            sizer->Add(row, 0, wxEXPAND, 0);

            crcOut = new wxStaticText(panel, wxID_ANY, "CRC: (none)");
            sizer->Add(crcOut, 0, wxALL, 5);
        };

        addBiosRow("GB BIOS:", gbBiosPathText_, gbBiosButton_, gbBiosCrcLabel_);
        addBiosRow("CGB BIOS:", cgbBiosPathText_, cgbBiosButton_, cgbBiosCrcLabel_);
        addBiosRow("GBA BIOS:", gbaBiosPathText_, gbaBiosButton_, gbaBiosCrcLabel_);

        // Device selection
        wxStaticText *deviceLabel = new wxStaticText(panel, wxID_ANY, "Device to Emulate:");
        sizer->Add(deviceLabel, 0, wxALL, 10);

        deviceChoice_ = new wxChoice(panel, wxID_ANY);
        deviceChoice_->Append("Game Boy");
        deviceChoice_->Append("Game Boy Color");
        deviceChoice_->Append("Game Boy Advance");
        deviceChoice_->SetSelection(0);
        sizer->Add(deviceChoice_, 0, wxEXPAND | wxALL, 5);

        panel->SetSizer(sizer);
        notebook->AddPage(panel, "System", true);
    }

    void SettingsView::createInputTab(wxNotebook *notebook) {
        inputPanel_            = new wxPanel(notebook);
        auto *sizer            = new wxBoxSizer(wxVERTICAL);

        // Instruction label
        inputInstructionLabel_ = new wxStaticText(
                inputPanel_, wxID_ANY, "Select a button to change its binding.");
        sizer->Add(inputInstructionLabel_, 0, wxALL, 2);

        recordingHintLabel_ = new wxStaticText(
                inputPanel_, wxID_ANY, "Press Escape to cancel recording. Press Delete to clear binding.");
        recordingHintLabel_->Hide();
        sizer->Add(recordingHintLabel_, 0, wxALL, 2);

        // Game Boy input widget (Top)
        inputWidget_ = new Widgets::GameBoyInputWidget(inputPanel_);
        inputWidget_->SetMinSize(wxSize(400, 180));
        sizer->Add(inputWidget_, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 10);

        // Lists Container (Bottom)
        auto *listsSizer = new wxBoxSizer(wxHORIZONTAL);

        // D-Pad List (Left)
        auto *leftSizer  = new wxBoxSizer(wxVERTICAL);
        leftSizer->SetMinSize(wxSize(100, 100));
        auto *dpadLabel = new wxStaticText(inputPanel_, wxID_ANY, "D-Pad");
        leftSizer->Add(dpadLabel, 0, wxALL, 5);

        dpadList_ = new wxListCtrl(
                inputPanel_,
                wxID_ANY,
                wxDefaultPosition,
                wxSize(100, 100),
                wxLC_REPORT | wxLC_SINGLE_SEL | wxLC_NO_HEADER);
        dpadList_->InsertColumn(0, "Button", wxLIST_FORMAT_LEFT, 80);
        dpadList_->InsertColumn(1, "Binding", wxLIST_FORMAT_LEFT, 135);
        leftSizer->Add(dpadList_, 1, wxEXPAND | wxALL, 0);

        listsSizer->Add(leftSizer, 1, wxEXPAND | wxALL, 5);

        // Action List (Right)
        auto *rightSizer = new wxBoxSizer(wxVERTICAL);
        rightSizer->SetMinSize(wxSize(100, 100));
        auto *actionLabel = new wxStaticText(inputPanel_, wxID_ANY, "Action Buttons");
        rightSizer->Add(actionLabel, 0, wxALL, 5);

        actionList_ = new wxListCtrl(
                inputPanel_,
                wxID_ANY,
                wxDefaultPosition,
                wxSize(100, 100),
                wxLC_REPORT | wxLC_SINGLE_SEL | wxLC_NO_HEADER);
        actionList_->InsertColumn(0, "Button", wxLIST_FORMAT_LEFT, 80);
        actionList_->InsertColumn(1, "Binding", wxLIST_FORMAT_LEFT, 135);
        rightSizer->Add(actionList_, 1, wxEXPAND | wxALL, 0);

        listsSizer->Add(rightSizer, 1, wxEXPAND | wxALL, 5);

        sizer->Add(listsSizer, 1, wxEXPAND | wxALL, 5);

        // Auto-resize columns
        auto resizeColumn = [](wxListCtrl *list) {
            if(!list) {
                return;
            }
            int width     = list->GetClientSize().GetWidth();
            int col0Width = list->GetColumnWidth(0);
            int remaining = width - col0Width;
            if(remaining > 0) {
                list->SetColumnWidth(1, remaining);
            }
        };

        dpadList_->Bind(wxEVT_SIZE, [resizeColumn, this](wxSizeEvent &event) {
            resizeColumn(dpadList_);
            event.Skip();
        });

        actionList_->Bind(wxEVT_SIZE, [resizeColumn, this](wxSizeEvent &event) {
            resizeColumn(actionList_);
            event.Skip();
        });

        inputPanel_->SetSizer(sizer);
        inputPanel_->Layout(); // Force layout update
        notebook->AddPage(inputPanel_, "Input", false);
    }

    void SettingsView::createAudioTab(wxNotebook *notebook) {
        wxPanel    *panel       = new wxPanel(notebook);
        wxBoxSizer *sizer       = new wxBoxSizer(wxVERTICAL);

        // Audio device selection
        auto       *deviceLabel = new wxStaticText(panel, wxID_ANY, "Output Device:");
        sizer->Add(deviceLabel, 0, wxALL, 5);

        audioDeviceChoice_ = new wxChoice(panel, wxID_ANY);
        audioDeviceChoice_->Append("Default");
        audioDeviceChoice_->SetSelection(0);
        sizer->Add(audioDeviceChoice_, 0, wxEXPAND | wxALL, 5);

        // Volume slider
        auto *volumeLabel = new wxStaticText(panel, wxID_ANY, "Master Volume:");
        sizer->Add(volumeLabel, 0, wxALL, 10);

        volumeSlider_ = new wxSlider(
                panel, wxID_ANY, 100, 0, 150, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_LABELS);
        sizer->Add(volumeSlider_, 0, wxEXPAND | wxALL, 5);

        // Channel disabling (for debugging)
        auto *channelLabel = new wxStaticText(panel, wxID_ANY, "Disable Audio Channels (for debugging):");
        sizer->Add(channelLabel, 0, wxALL, 10);

        channel1Check_ = new wxCheckBox(panel, wxID_ANY, "Channel 1 (Pulse)");
        channel1Check_->SetValue(true);
        sizer->Add(channel1Check_, 0, wxALL, 5);

        channel2Check_ = new wxCheckBox(panel, wxID_ANY, "Channel 2 (Pulse)");
        channel2Check_->SetValue(true);
        sizer->Add(channel2Check_, 0, wxALL, 5);

        channel3Check_ = new wxCheckBox(panel, wxID_ANY, "Channel 3 (Wave)");
        channel3Check_->SetValue(true);
        sizer->Add(channel3Check_, 0, wxALL, 5);

        channel4Check_ = new wxCheckBox(panel, wxID_ANY, "Channel 4 (Noise)");
        channel4Check_->SetValue(true);
        sizer->Add(channel4Check_, 0, wxALL, 5);

        panel->SetSizer(sizer);
        notebook->AddPage(panel, "Audio", false);
    }

    void SettingsView::createVideoTab(wxNotebook *notebook) {
        auto *panel        = new wxPanel(notebook);
        auto *sizer        = new wxBoxSizer(wxVERTICAL);

        // Color profile
        auto *profileLabel = new wxStaticText(panel, wxID_ANY, "Color Profile:");
        sizer->Add(profileLabel, 0, wxALL, 5);

        colorProfileChoice_ = new wxChoice(panel, wxID_ANY);
        colorProfileChoice_->Append("Original Game Boy");
        colorProfileChoice_->Append("Game Boy Color");
        colorProfileChoice_->Append("Custom");
        colorProfileChoice_->SetSelection(0);
        sizer->Add(colorProfileChoice_, 0, wxEXPAND | wxALL, 5);

        // Custom palette panel with color palette widget
        customPalettePanel_     = new wxPanel(panel);
        wxBoxSizer *customSizer = new wxBoxSizer(wxVERTICAL);

        auto       *customLabel = new wxStaticText(customPalettePanel_, wxID_ANY, "Custom Palette Colors:");
        customSizer->Add(customLabel, 0, wxALL, 5);

        paletteWidget_ = new Widgets::ColorPaletteWidget(customPalettePanel_);
        paletteWidget_->setEditable(true);
        customSizer->Add(paletteWidget_, 0, wxALL, 5);

        customPalettePanel_->SetSizer(customSizer);
        customPalettePanel_->Hide(); // Hidden by default
        sizer->Add(customPalettePanel_, 0, wxEXPAND | wxALL, 5);

        // Filter selection
        auto *filterLabel = new wxStaticText(panel, wxID_ANY, "Display Filter:");
        sizer->Add(filterLabel, 0, wxALL, 10);

        filterChoice_ = new wxChoice(panel, wxID_ANY);
        filterChoice_->Append("None (Sharp Pixels)");
        filterChoice_->Append("Nearest Neighbor");
        filterChoice_->Append("Bilinear");
        filterChoice_->Append("Scale2x");
        filterChoice_->SetSelection(0);
        sizer->Add(filterChoice_, 0, wxEXPAND | wxALL, 5);

        // Placement Strategy
        auto *placementLabel = new wxStaticText(panel, wxID_ANY, "Aspect Ratio:");
        sizer->Add(placementLabel, 0, wxALL, 10);

        placementChoice_ = new wxChoice(panel, wxID_ANY);
        placementChoice_->Append("Static (Fixed Scale)");
        placementChoice_->Append("Auto-Fit (Aspect Ratio)");
        placementChoice_->Append("Stretch (Fill Window)");
        placementChoice_->SetSelection(0);
        sizer->Add(placementChoice_, 0, wxEXPAND | wxALL, 5);

        // Scale selection (only for Static placement)
        scalePanel_ = new wxPanel(panel, wxID_ANY);
        auto *scaleSizer = new wxBoxSizer(wxVERTICAL);
        
        scaleLabel_ = new wxStaticText(scalePanel_, wxID_ANY, "Display Scale:");
        scaleSizer->Add(scaleLabel_, 0, wxALL, 10);

        scaleChoice_ = new wxChoice(scalePanel_, wxID_ANY);
        scaleChoice_->Append("1x (160x144)");
        scaleChoice_->Append("2x (320x288)");
        scaleChoice_->Append("3x (480x432)");
        scaleChoice_->Append("4x (640x576)");
        scaleChoice_->Append("5x (800x720)");
        scaleChoice_->Append("6x (960x864)");
        scaleChoice_->SetSelection(1); // Default to 2x
        scaleSizer->Add(scaleChoice_, 0, wxEXPAND | wxALL, 5);

        scalePanel_->SetSizer(scaleSizer);
        sizer->Add(scalePanel_, 0, wxEXPAND);

        panel->SetSizer(sizer);
        notebook->AddPage(panel, "Video", false);

        // Bind events
        placementChoice_->Bind(wxEVT_CHOICE, [this](wxCommandEvent &) {
            bool isStatic = (placementChoice_->GetSelection() == 0);
            scalePanel_->Show(isStatic);
            if(scalePanel_->GetParent()) {
                scalePanel_->GetParent()->Layout();
            }
        });
    }

    wxSizer *SettingsView::createButtonSizer() {
        auto *sizer = new wxBoxSizer(wxHORIZONTAL);

        // Add stretch to push buttons to the right
        sizer->AddStretchSpacer(1);

        okButton_ = new wxButton(this, wxID_OK, "OK");
        sizer->Add(okButton_, 0, wxALL, 5);

        cancelButton_ = new wxButton(this, wxID_CANCEL, "Cancel");
        sizer->Add(cancelButton_, 0, wxALL, 5);

        applyButton_ = new wxButton(this, wxID_APPLY, "Apply");
        sizer->Add(applyButton_, 0, wxALL, 5);

        return sizer;
    }

    void SettingsView::loadFromModel(const Models::SettingsModel &settings) {
        // System tab
        gbBiosPathText_->SetValue(settings.gb_bios_path);
        cgbBiosPathText_->SetValue(settings.cgb_bios_path);
        gbaBiosPathText_->SetValue(settings.gba_bios_path);

        int deviceIndex = 0;
        switch(settings.device) {
        case Models::Device::GameBoy:        deviceIndex = 0; break;
        case Models::Device::GameBoyColor:   deviceIndex = 1; break;
        case Models::Device::GameBoyAdvance: deviceIndex = 2; break;
        }
        deviceChoice_->SetSelection(deviceIndex);

        // Audio tab

        if(settings.audio_device.empty()) {

            audioDeviceChoice_->SetStringSelection("Default");

        } else {

            audioDeviceChoice_->SetStringSelection(settings.audio_device);
        }

        volumeSlider_->SetValue(static_cast<int>(settings.audio_volume * 100.0f));

        const auto &disabled = settings.disabled_channels;
        channel1Check_->SetValue(std::find(disabled.begin(), disabled.end(), 1) != disabled.end());
        channel2Check_->SetValue(std::find(disabled.begin(), disabled.end(), 2) != disabled.end());
        channel3Check_->SetValue(std::find(disabled.begin(), disabled.end(), 3) != disabled.end());
        channel4Check_->SetValue(std::find(disabled.begin(), disabled.end(), 4) != disabled.end());

        // Video tab
        int profileIndex = 0;
        switch(settings.color_profile) {
        case Models::ColorProfile::OriginalGameBoy: profileIndex = 0; break;
        case Models::ColorProfile::GameBoyColor:    profileIndex = 1; break;
        case Models::ColorProfile::Custom:          profileIndex = 2; break;
        }
        colorProfileChoice_->SetSelection(profileIndex);

        // Load custom palette into widget
        paletteWidget_->setPalette(settings.custom_palette);

        // Show/hide custom palette panel based on profile
        if(settings.color_profile == Models::ColorProfile::Custom) {
            customPalettePanel_->Show();
        } else {
            customPalettePanel_->Hide();
        }

        int filterIndex = 0;
        switch(settings.filter) {
        case Models::Filter::None:            filterIndex = 0; break;
        case Models::Filter::NearestNeighbor: filterIndex = 1; break;
        case Models::Filter::Bilinear:        filterIndex = 2; break;
        case Models::Filter::Scale2x:         filterIndex = 3; break;
        }
        filterChoice_->SetSelection(filterIndex);

        int placementIndex = 0;
        switch(settings.placement) {
        case PlacementStrategy::Static:  placementIndex = 0; break;
        case PlacementStrategy::AutoFit: placementIndex = 1; break;
        case PlacementStrategy::Stretch: placementIndex = 2; break;
        }
        placementChoice_->SetSelection(placementIndex);

        // Show/hide scale controls
        bool isStatic = (settings.placement == PlacementStrategy::Static);
        scalePanel_->Show(isStatic);

        int scaleIndex = 1; // Default to 2x
        if(settings.display_scale >= 0.9f && settings.display_scale <= 1.1f) {
            scaleIndex = 0;
        } else if(settings.display_scale >= 1.9f && settings.display_scale <= 2.1f) {
            scaleIndex = 1;
        } else if(settings.display_scale >= 2.9f && settings.display_scale <= 3.1f) {
            scaleIndex = 2;
        } else if(settings.display_scale >= 3.9f && settings.display_scale <= 4.1f) {
            scaleIndex = 3;
        } else if(settings.display_scale >= 4.9f && settings.display_scale <= 5.1f) {
            scaleIndex = 4;
        } else if(settings.display_scale >= 5.9f && settings.display_scale <= 6.1f) {
            scaleIndex = 5;
        }
        scaleChoice_->SetSelection(scaleIndex);
    }

    void SettingsView::saveToModel(Models::SettingsModel &settings) const {
        // System tab
        settings.gb_bios_path  = gbBiosPathText_->GetValue().ToStdString();
        settings.cgb_bios_path = cgbBiosPathText_->GetValue().ToStdString();
        settings.gba_bios_path = gbaBiosPathText_->GetValue().ToStdString();

        switch(deviceChoice_->GetSelection()) {
        case 0:  settings.device = Models::Device::GameBoy; break;
        case 1:  settings.device = Models::Device::GameBoyColor; break;
        case 2:  settings.device = Models::Device::GameBoyAdvance; break;
        default: settings.device = Models::Device::GameBoy; break;
        }

        // Audio tab
        settings.audio_volume = (float)volumeSlider_->GetValue() / 100.0f;
        std::string selection = audioDeviceChoice_->GetStringSelection().ToStdString();
        settings.audio_device = (selection == "Default") ? "" : selection;

        settings.disabled_channels.clear();
        if(channel1Check_->GetValue()) {
            settings.disabled_channels.push_back(1);
        }
        if(channel2Check_->GetValue()) {
            settings.disabled_channels.push_back(2);
        }
        if(channel3Check_->GetValue()) {
            settings.disabled_channels.push_back(3);
        }
        if(channel4Check_->GetValue()) {
            settings.disabled_channels.push_back(4);
        }

        // Video tab
        switch(colorProfileChoice_->GetSelection()) {
        case 0:  settings.color_profile = Models::ColorProfile::OriginalGameBoy; break;
        case 1:  settings.color_profile = Models::ColorProfile::GameBoyColor; break;
        case 2:  settings.color_profile = Models::ColorProfile::Custom; break;
        default: settings.color_profile = Models::ColorProfile::OriginalGameBoy; break;
        }

        // Save custom palette from widget
        settings.custom_palette = paletteWidget_->getPalette();

        switch(filterChoice_->GetSelection()) {
        case 0:  settings.filter = Models::Filter::None; break;
        case 1:  settings.filter = Models::Filter::NearestNeighbor; break;
        case 2:  settings.filter = Models::Filter::Bilinear; break;
        case 3:  settings.filter = Models::Filter::Scale2x; break;
        default: settings.filter = Models::Filter::None; break;
        }

        switch(placementChoice_->GetSelection()) {
        case 0:  settings.placement = PlacementStrategy::Static; break;
        case 1:  settings.placement = PlacementStrategy::AutoFit; break;
        case 2:  settings.placement = PlacementStrategy::Stretch; break;
        default: settings.placement = PlacementStrategy::Static; break;
        }

        switch(scaleChoice_->GetSelection()) {
        case 0:  settings.display_scale = 1.0f; break;
        case 1:  settings.display_scale = 2.0f; break;
        case 2:  settings.display_scale = 3.0f; break;
        case 3:  settings.display_scale = 4.0f; break;
        case 4:  settings.display_scale = 5.0f; break;
        case 5:  settings.display_scale = 6.0f; break;
        default: settings.display_scale = 2.0f; break;
        }
    }

    void SettingsView::onColorProfileChanged(wxCommandEvent &event) {
        // Show custom palette panel only when Custom profile is selected
        bool isCustom = (colorProfileChoice_->GetSelection() == 2);
        if(isCustom) {
            customPalettePanel_->Show();
        } else {
            customPalettePanel_->Hide();
        }
        customPalettePanel_->GetParent()->Layout();
    }

} // namespace Silver::Views
