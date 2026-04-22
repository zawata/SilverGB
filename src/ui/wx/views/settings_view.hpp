#pragma once

#include <wx/choice.h>
#include <wx/dialog.h>
#include <wx/listctrl.h>
#include <wx/notebook.h>
#include <wx/slider.h>
#include <wx/wx.h>

#include "models/settings_model.hpp"
#include "widgets/color_palette_widget.hpp"
#include "widgets/gameboy_input_widget.hpp"

namespace Silver::Views {

    /// Settings dialog view - passive UI component
    /// Contains NO business logic, only presentation
    class SettingsView: public wxDialog {
    public:
        explicit SettingsView(wxWindow *parent);
        virtual ~SettingsView() = default;

        // Presentation methods (called by Presenter)
        void                         loadFromModel(const Models::SettingsModel &settings);
        void                         saveToModel(Models::SettingsModel &settings) const;

        // Widget access for event binding
        wxButton                    *gbBiosButton() { return gbBiosButton_; }
        wxButton                    *cgbBiosButton() { return cgbBiosButton_; }
        wxButton                    *gbaBiosButton() { return gbaBiosButton_; }
        wxTextCtrl                  *gbBiosPathText() { return gbBiosPathText_; }
        wxTextCtrl                  *cgbBiosPathText() { return cgbBiosPathText_; }
        wxTextCtrl                  *gbaBiosPathText() { return gbaBiosPathText_; }
        wxStaticText                *gbBiosCrcLabel() { return gbBiosCrcLabel_; }
        wxStaticText                *cgbBiosCrcLabel() { return cgbBiosCrcLabel_; }
        wxStaticText                *gbaBiosCrcLabel() { return gbaBiosCrcLabel_; }
        wxButton                    *okButton() { return okButton_; }
        wxButton                    *cancelButton() { return cancelButton_; }
        wxButton                    *applyButton() { return applyButton_; }
        wxChoice                    *colorProfileChoice() { return colorProfileChoice_; }
        Widgets::GameBoyInputWidget *inputWidget() { return inputWidget_; }
        wxListCtrl                  *dpadList() { return dpadList_; }
        wxListCtrl                  *actionList() { return actionList_; }
        wxNotebook                  *notebook() { return notebook_; }
        wxPanel                     *inputPanel() { return inputPanel_; }
        wxStaticText                *inputInstructionLabel() { return inputInstructionLabel_; }
        wxStaticText                *recordingHintLabel() { return recordingHintLabel_; }
        [[nodiscard]] bool           isInputTabActive() const { return inputPanel_ && inputPanel_->IsShown(); }

        // Audio widgets
        wxChoice                    *audioDeviceChoice() { return audioDeviceChoice_; }
        wxSlider                    *volumeSlider() { return volumeSlider_; }
        wxCheckBox                  *channel1Check() { return channel1Check_; }
        wxCheckBox                  *channel2Check() { return channel2Check_; }
        wxCheckBox                  *channel3Check() { return channel3Check_; }
        wxCheckBox                  *channel4Check() { return channel4Check_; }

    private:
        void                         createSystemTab(wxNotebook *notebook);
        void                         createInputTab(wxNotebook *notebook);
        void                         createAudioTab(wxNotebook *notebook);
        void                         createVideoTab(wxNotebook *notebook);
        void                         onColorProfileChanged(wxCommandEvent &event);
        wxSizer                     *createButtonSizer();

        // Pointer to notebook for tab management
        wxNotebook                  *notebook_;

        // System tab widgets
        wxTextCtrl                  *gbBiosPathText_;
        wxButton                    *gbBiosButton_;
        wxStaticText                *gbBiosCrcLabel_;
        wxTextCtrl                  *cgbBiosPathText_;
        wxButton                    *cgbBiosButton_;
        wxStaticText                *cgbBiosCrcLabel_;
        wxTextCtrl                  *gbaBiosPathText_;
        wxButton                    *gbaBiosButton_;
        wxStaticText                *gbaBiosCrcLabel_;
        wxChoice                    *deviceChoice_;

        // Input tab widgets
        wxPanel                     *inputPanel_;
        Widgets::GameBoyInputWidget *inputWidget_;
        wxListCtrl                  *dpadList_;
        wxListCtrl                  *actionList_;
        wxStaticText                *inputInstructionLabel_;
        wxStaticText                *recordingHintLabel_;

        // Audio tab widgets
        wxChoice                    *audioDeviceChoice_;
        wxSlider                    *volumeSlider_;
        wxCheckBox                  *channel1Check_;
        wxCheckBox                  *channel2Check_;
        wxCheckBox                  *channel3Check_;
        wxCheckBox                  *channel4Check_;

        // Video tab widgets
        wxChoice                    *colorProfileChoice_;
        wxPanel                     *customPalettePanel_;
        Widgets::ColorPaletteWidget *paletteWidget_;
        wxChoice                    *filterChoice_;
        wxChoice                    *placementChoice_;
        wxStaticText                *scaleLabel_;
        wxChoice                    *scaleChoice_;
        wxPanel                     *scalePanel_;

        // Dialog buttons
        wxButton                    *okButton_;
        wxButton                    *cancelButton_;
        wxButton                    *applyButton_;
    };

} // namespace Silver::Views
