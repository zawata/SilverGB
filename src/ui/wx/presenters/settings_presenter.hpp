#pragma once

#include <wx/event.h>

#include "models/app_model.hpp"
#include "views/settings_view.hpp"

namespace Silver::Presenters {
    /// Settings dialog presenter - mediates between SettingsModel and SettingsView
    /// Contains all business logic and event handling
    class SettingsPresenter: public wxEvtHandler {
    public:
        SettingsPresenter(Models::AppModel &appModel, wxWindow *parent);
        ~SettingsPresenter() = default;

        void show();
        int  showModal();

    private:
        void                                populateView();
        void                                bindEvents();
        void                                refreshInputList();

        // Event handlers
        void                                onBiosButtonClick(wxCommandEvent &event);
        void                                onOkButtonClick(wxCommandEvent &event);
        void                                onCancelButtonClick(wxCommandEvent &event);
        void                                onApplyButtonClick(wxCommandEvent &event);

        // Input tab handlers
        void                                onDpadListSelected(wxListEvent &event);
        void                                onActionListSelected(wxListEvent &event);
        void                                onInputWidgetClick(Models::EmulatorButton button);
        void                                onListLeftDown(wxMouseEvent &event);
        void                                onSettingsKeyDown(wxKeyEvent &event);
        void                                onSettingsKeyUp(wxKeyEvent &event);
        void                                onNoopKey(wxKeyEvent &event);

        void                                updateBinding(Models::EmulatorButton btn, int keyCode);
        void                                deselectOtherList(wxListCtrl *list);
        void                                selectButtonInList(Models::EmulatorButton btn);
        void                                trySelectNextButtonInList();
        void                                clearSelection();

        Models::AppModel                   &appModel_; // Reference to AppModel
        Views::SettingsView                *view_;     // Owned by wxWidgets

        // Helper to map row index to EmulatorButton
        std::vector<Models::EmulatorButton> dpadButtons_;
        std::vector<Models::EmulatorButton> actionButtons_;
    };

} // namespace Silver::Presenters
