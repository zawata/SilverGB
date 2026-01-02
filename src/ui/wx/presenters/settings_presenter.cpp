#include "settings_presenter.hpp"

#include <wx/filedlg.h>
#include <wx/msgdlg.h>

#include "wx/choice.h"

namespace Silver::Presenters {

    SettingsPresenter::SettingsPresenter(Models::AppModel &appModel, wxWindow *parent) :
        appModel_(appModel), view_(new Views::SettingsView(parent)) {

        // Define button groups
        dpadButtons_
                = {Models::EmulatorButton::Up,
                   Models::EmulatorButton::Down,
                   Models::EmulatorButton::Left,
                   Models::EmulatorButton::Right};

        actionButtons_
                = {Models::EmulatorButton::A,
                   Models::EmulatorButton::B,
                   Models::EmulatorButton::Start,
                   Models::EmulatorButton::Select};

        populateView();
        bindEvents();
    }

    void SettingsPresenter::populateView() {
        view_->loadFromModel(appModel_.settings);
        refreshInputList();
    }

    void SettingsPresenter::bindEvents() {
        // Connect view events to this presenter
        view_->biosButton()->Bind(wxEVT_BUTTON, &SettingsPresenter::onBiosButtonClick, this);
        view_->okButton()->Bind(wxEVT_BUTTON, &SettingsPresenter::onOkButtonClick, this);
        view_->cancelButton()->Bind(wxEVT_BUTTON, &SettingsPresenter::onCancelButtonClick, this);
        view_->applyButton()->Bind(wxEVT_BUTTON, &SettingsPresenter::onApplyButtonClick, this);

        // Input List Events
        view_->dpadList()->Bind(wxEVT_LIST_ITEM_SELECTED, &SettingsPresenter::onDpadListSelected, this);
        view_->dpadList()->Bind(wxEVT_LEFT_DOWN, &SettingsPresenter::onListLeftDown, this);

        view_->actionList()->Bind(wxEVT_LIST_ITEM_SELECTED, &SettingsPresenter::onActionListSelected, this);
        view_->actionList()->Bind(wxEVT_LEFT_DOWN, &SettingsPresenter::onListLeftDown, this);

        // Widget Callback
        view_->inputWidget()->setButtonCallback([this](Models::EmulatorButton btn) { this->onInputWidgetClick(btn); });

        // Global Key Events
        view_->Bind(wxEVT_CHAR_HOOK, &SettingsPresenter::onSettingsKeyDown, this);
        view_->Bind(wxEVT_KEY_UP, &SettingsPresenter::onSettingsKeyUp, this);

        // Bind KeyUp to children to ensure we catch it when they have focus
        view_->dpadList()->Bind(wxEVT_KEY_UP, &SettingsPresenter::onSettingsKeyUp, this);
        view_->actionList()->Bind(wxEVT_KEY_UP, &SettingsPresenter::onSettingsKeyUp, this);
        view_->inputWidget()->Bind(wxEVT_KEY_UP, &SettingsPresenter::onSettingsKeyUp, this);
    }

    void SettingsPresenter::refreshInputList() {
        auto populateList = [&](wxListCtrl *list, const std::vector<Models::EmulatorButton> &buttons) {
            list->DeleteAllItems();
            for(size_t i = 0; i < buttons.size(); ++i) {
                Models::EmulatorButton btn = buttons[i];

                // Get button name
                wxString               name;
                switch(btn) {
                case Models::EmulatorButton::Up:     name = "Up"; break;
                case Models::EmulatorButton::Down:   name = "Down"; break;
                case Models::EmulatorButton::Left:   name = "Left"; break;
                case Models::EmulatorButton::Right:  name = "Right"; break;
                case Models::EmulatorButton::A:      name = "A"; break;
                case Models::EmulatorButton::B:      name = "B"; break;
                case Models::EmulatorButton::Start:  name = "Start"; break;
                case Models::EmulatorButton::Select: name = "Select"; break;
                default:                             name = "Unknown"; break;
                }

                // Get binding
                wxString binding = "None";
                if(appModel_.settings.button_mappings.count(btn) && !appModel_.settings.button_mappings[btn].empty()) {
                    uint32_t code       = appModel_.settings.button_mappings[btn].front().input_code;
                    wxString bindingStr = wxString::Format("%s", wxAcceleratorEntry(0, (int)code).ToString());
                }

                long itemIndex = list->InsertItem(i, name);
                list->SetItem(itemIndex, 1, binding);
            }
        };

        populateList(view_->dpadList(), dpadButtons_);
        populateList(view_->actionList(), actionButtons_);
    }

    void SettingsPresenter::deselectOtherList(wxListCtrl *list) {
        long item = -1;
        while((item = list->GetNextItem(item, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED)) != -1) {
            list->SetItemState(item, 0, wxLIST_STATE_SELECTED);
        }
    }

    void SettingsPresenter::clearSelection() {
        deselectOtherList(view_->dpadList());
        deselectOtherList(view_->actionList());
        view_->inputWidget()->setSelectedButton(std::nullopt);
        view_->inputInstructionLabel()->SetLabel("Select a button from the list or image to change its binding.");
    }

    void SettingsPresenter::onListLeftDown(wxMouseEvent &event) {
        std::cout << "List Left Down Event\n";
        wxListCtrl *list = wxDynamicCast(event.GetEventObject(), wxListCtrl);
        if(!list) {
            return;
        }

        int  flags;
        long index = list->HitTest(event.GetPosition(), flags);

        if(index != wxNOT_FOUND) {
            if(list->GetItemState(index, wxLIST_STATE_SELECTED) & wxLIST_STATE_SELECTED) {
                clearSelection();
                return;
            } else if(list == view_->dpadList()) {
                Models::EmulatorButton btn = dpadButtons_[index];
                selectButtonInList(btn);
            } else if(list == view_->actionList()) {
                Models::EmulatorButton btn = actionButtons_[index];
                selectButtonInList(btn);
            }
        }

        event.Skip();
    }

    void SettingsPresenter::onDpadListSelected(wxListEvent &event) { std::cout << "D-Pad List Selected Event\n"; }

    void SettingsPresenter::onActionListSelected(wxListEvent &event) { std::cout << "Action List Selected Event\n"; }

    void SettingsPresenter::onInputWidgetClick(Models::EmulatorButton button) {
        std::cout << "Input Widget Click Event\n";
        auto current = view_->inputWidget()->getSelectedButton();
        if(current.has_value() && current.value() == button) {
            clearSelection();
        } else {
            selectButtonInList(button);
        }
    }

    void SettingsPresenter::selectButtonInList(Models::EmulatorButton button) {
        auto findAndSelect = [&](wxListCtrl *list, const std::vector<Models::EmulatorButton> &buttons) -> bool {
            for(size_t i = 0; i < buttons.size(); ++i) {
                if(buttons[i] == button) {
                    list->SetItemState(i, wxLIST_STATE_SELECTED, wxLIST_STATE_SELECTED);
                    list->EnsureVisible(i);
                    return true;
                }
            }
            return false;
        };

        if(findAndSelect(view_->dpadList(), dpadButtons_)) {
            // Found in DPad, deselect Action
            deselectOtherList(view_->actionList());
            view_->inputWidget()->setSelectedButton(button);
            view_->inputInstructionLabel()->SetLabel(
                    "Press a key to bind to "
                    + view_->dpadList()->GetItemText(
                            view_->dpadList()->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED))
                    + ".");
        } else if(findAndSelect(view_->actionList(), actionButtons_)) {
            // Found in Action, deselect DPad
            deselectOtherList(view_->dpadList());
            view_->inputWidget()->setSelectedButton(button);
            view_->inputInstructionLabel()->SetLabel(
                    "Press a key to bind to "
                    + view_->actionList()->GetItemText(
                            view_->actionList()->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED))
                    + ".");
        }
    }

    void SettingsPresenter::trySelectNextButtonInList() {

        long idx = view_->dpadList()->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
        if(idx != wxNOT_FOUND) {
            view_->dpadList()->SetItemState(idx, 0, wxLIST_STATE_SELECTED);
            if(idx + 1 < static_cast<long>(dpadButtons_.size())) {
                selectButtonInList(dpadButtons_[idx + 1]);
            } else {
                selectButtonInList(actionButtons_[0]);
            }
            return;
        }

        idx = view_->actionList()->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
        if(idx != wxNOT_FOUND) {
            view_->actionList()->SetItemState(idx, 0, wxLIST_STATE_SELECTED);
            if(idx + 1 < static_cast<long>(actionButtons_.size())) {
                selectButtonInList(actionButtons_[idx + 1]);
            } else {
                clearSelection();
            }
            return;
        }
    }

    void SettingsPresenter::onNoopKey(wxKeyEvent &event) {
        // Intentionally do not Skip() to consume the event
        // and prevent the list control from processing it.
    }

    void SettingsPresenter::onSettingsKeyDown(wxKeyEvent &event) {
        if(event.GetKeyCode() == WXK_TAB) {
            // Allow tab to work for navigation
            event.Skip();
            return;
        }

        // if input tab is not focused
        if(!view_->isInputTabFocused()) {
            event.Skip();
            return;
        }

        auto inEditMode = view_->inputWidget()->getSelectedButton().has_value();

        if(inEditMode) {
            if(event.GetKeyCode() == WXK_ESCAPE) {
                clearSelection();
            } else {
                updateBinding(view_->inputWidget()->getSelectedButton().value(), event.GetKeyCode());
            }

            return;
        }

        auto isEnter = (event.GetKeyCode() == WXK_RETURN) || (event.GetKeyCode() == WXK_NUMPAD_ENTER);
        long idx     = wxNOT_FOUND;

        idx          = view_->dpadList()->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
        if(view_->dpadList()->HasFocus() && isEnter && idx != wxNOT_FOUND) {
            Models::EmulatorButton btn = dpadButtons_[idx];
            selectButtonInList(btn);
            return;
        }

        idx = view_->actionList()->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
        if(view_->actionList()->HasFocus() && isEnter && idx != wxNOT_FOUND) {
            Models::EmulatorButton btn = actionButtons_[idx];
            selectButtonInList(btn);
            return;
        }

        int keyCode = event.GetKeyCode();
        for(const auto &[btn, mappings] : appModel_.settings.button_mappings) {
            for(const auto &mapping : mappings) {
                if(mapping.device_type == Models::DeviceType::Keyboard && mapping.input_code == (uint32_t)keyCode) {
                    view_->inputWidget()->setButtonPressed(btn, true);
                }
            }
        }
        event.Skip();
    }

    void SettingsPresenter::onSettingsKeyUp(wxKeyEvent &event) {
        if(view_->inputWidget()->getSelectedButton().has_value()) {
            event.Skip();
            return;
        }

        int keyCode = event.GetKeyCode();
        for(const auto &[btn, mappings] : appModel_.settings.button_mappings) {
            for(const auto &mapping : mappings) {
                if(mapping.device_type == Models::DeviceType::Keyboard && mapping.input_code == (uint32_t)keyCode) {
                    view_->inputWidget()->setButtonPressed(btn, false);
                }
            }
        }
        event.Skip();
    }

    void SettingsPresenter::updateBinding(Models::EmulatorButton btn, int keyCode) {
        // Ignore navigation keys
        if(keyCode == WXK_TAB || keyCode == WXK_ESCAPE) {
            return;
        }

        // Update model
        Models::InputMapping mapping;
        mapping.device_type = Models::DeviceType::Keyboard;
        mapping.input_code  = keyCode;

        appModel_.settings.button_mappings[btn].clear();
        appModel_.settings.button_mappings[btn].push_back(mapping);

        // Update UI Text
        wxString bindingStr = wxString::Format("%s", wxAcceleratorEntry(0, keyCode).ToString());

        // Find which list to update
        auto     updateList = [&](wxListCtrl *list, const std::vector<Models::EmulatorButton> &buttons) {
            for(size_t i = 0; i < buttons.size(); ++i) {
                if(buttons[i] == btn) {
                    list->SetItem(i, 1, bindingStr);
                    break;
                }
            }
        };

        updateList(view_->dpadList(), dpadButtons_);
        updateList(view_->actionList(), actionButtons_);

        if(view_->dpadList()->HasFocus()) {
            view_->dpadList()->SetFocus();
        } else if(view_->actionList()->HasFocus()) {
            view_->actionList()->SetFocus();
        }

        trySelectNextButtonInList();
    }

    void SettingsPresenter::show() { view_->Show(true); }

    int  SettingsPresenter::showModal() { return view_->ShowModal(); }

    void SettingsPresenter::onBiosButtonClick(wxCommandEvent &event) {
        wxFileDialog dialog(
                view_,
                "Select BIOS File",
                "",
                "",
                "BIOS Files (*.bin;*.rom)|*.bin;*.rom|All files (*.*)|*.*",
                wxFD_OPEN | wxFD_FILE_MUST_EXIST);

        if(dialog.ShowModal() == wxID_OK) {
            wxString path = dialog.GetPath();
            wxMessageBox(
                    "BIOS file selection: " + path + "\n\nHash calculation will be implemented later.",
                    "BIOS Selection",
                    wxOK | wxICON_INFORMATION,
                    view_);
        }
    }

    void SettingsPresenter::onOkButtonClick(wxCommandEvent &event) {
        view_->saveToModel(appModel_.settings);
        if(!appModel_.saveSettings()) {
            wxLogWarning("Could not save settings to file");
        }

        // Populate tracker with new settings
        appModel_.settings.populateTracker(appModel_.tracker);

        view_->EndModal(wxID_OK);
    }

    void SettingsPresenter::onCancelButtonClick(wxCommandEvent &event) { view_->EndModal(wxID_CANCEL); }

    void SettingsPresenter::onApplyButtonClick(wxCommandEvent &event) {
        view_->saveToModel(appModel_.settings);
        if(!appModel_.saveSettings()) {
            wxLogWarning("Could not save settings to file");
        }

        // Populate tracker with new settings
        appModel_.settings.populateTracker(appModel_.tracker);
    }

} // namespace Silver::Presenters