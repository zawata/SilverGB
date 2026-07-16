#pragma once

#include <wx/event.h>

#include "util/event_emitter.hpp"

#include "models/app_model.hpp"
#include "views/settings_view.hpp"

namespace Silver::Presenters {
    /// Settings dialog presenter - mediates between SettingsModel and SettingsView
    /// Contains all business logic and event handling
    class SettingsPresenter: public wxEvtHandler {
    public:
        SettingsPresenter(Models::AppModel &appModel, wxWindow *parent);
        ~SettingsPresenter() override = default;

        void show();
        int  showModal();

    private:
        void                                  populateView();
        void                                  bindEvents();
        void                                  refreshInputList();

        // Event handlers
        void                                  onGbBiosButtonClick(wxCommandEvent &event);
        void                                  onCgbBiosButtonClick(wxCommandEvent &event);
        void                                  onGbaBiosButtonClick(wxCommandEvent &event);
        void                                  browseForBios(wxTextCtrl *pathText, wxStaticText *crcLabel);
        static void                                  refreshBiosCrc(const std::string &path, wxStaticText *crcLabel);
        void                                  refreshAllBiosCrcs();
        void                                  onOkButtonClick(wxCommandEvent &event);
        void                                  onCancelButtonClick(wxCommandEvent &event);
        void                                  onApplyButtonClick(wxCommandEvent &event);

        // Input tab handlers
        void                                  onDpadListSelected(wxListEvent &event);
        void                                  onActionListSelected(wxListEvent &event);
        void                                  onInputWidgetClick(Input::Button button);
        void                                  onListLeftDown(wxMouseEvent &event);
        void                                  onSettingsKeyDown(wxKeyEvent &event);
        void                                  onSettingsKeyUp(wxKeyEvent &event);
        void                                  onNoopKey(wxKeyEvent &event);
        void                                  onIdle(wxIdleEvent &event);

        void                                  onRecordingStatusChanged(Input::RecordingEvent event);

        void                                  updateInputWidgetState();
        static void                                  deselectOtherList(wxListCtrl *list);
        void                                  selectButtonInList(Input::Button button);
        void                                  clearSelection();

        Models::AppModel                     &appModel_; // Reference to AppModel
        Views::SettingsView                  *view_;     // Owned by wxWidgets

        Input::InputManager::ScopedCallbackId recordingCallback_;

        // Helper to map row index to EmulatorButton
        std::vector<Input::Button>            dpadButtons_;
        std::vector<Input::Button>            actionButtons_;
    };

} // namespace Silver::Presenters
