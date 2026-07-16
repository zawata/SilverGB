#include "settings_presenter.hpp"

#include <wx/filedlg.h>
#include <wx/msgdlg.h>

#include "ui/common/input/manager.hpp"
#include "util/file.hpp"

namespace Silver::Presenters {

    // Helper: Convert wxKeyEvent to GenericInput
    static Input::GenericInput fromWxKeyEvent(const wxKeyEvent &event) {
        return Input::makeKeyboardInput(event.GetKeyCode());
    }

    SettingsPresenter::SettingsPresenter(Models::AppModel &appModel, wxWindow *parent) :
        appModel_(appModel), view_(new Views::SettingsView(parent)) {

        // Define button groups
        dpadButtons_   = {Input::Button::Up, Input::Button::Down, Input::Button::Left, Input::Button::Right};
        actionButtons_ = {Input::Button::A, Input::Button::B, Input::Button::Start, Input::Button::Select};

        appModel_.inputManager->setRecordingOrder({
            Input::Button::Up,
            Input::Button::Down,
            Input::Button::Left,
            Input::Button::Right,
            Input::Button::A,
            Input::Button::B,
            Input::Button::Start,
            Input::Button::Select,
        });

        populateView();
        bindEvents();
    }

    void SettingsPresenter::populateView() {
        // Populate Audio Devices
        auto choice = view_->audioDeviceChoice();
        choice->Clear();
        choice->Append("Default");

        if(auto audioManager = appModel_.emulator.audioManager()) {
            auto devices = audioManager->get_audio_devices();
            for(const auto &dev : devices) {
                choice->Append(dev.name);
            }
        }
        choice->SetSelection(0);

        view_->loadFromModel(appModel_.settings);
        refreshAllBiosCrcs();
        refreshInputList();
    }

    void SettingsPresenter::bindEvents() {
        // Connect view events to this presenter by ID — widgets live in the view.
        view_->Bind(wxEVT_BUTTON, &SettingsPresenter::onGbBiosButtonClick, this, Views::SettingsView::ID_BIOS_GB);
        view_->Bind(wxEVT_BUTTON, &SettingsPresenter::onCgbBiosButtonClick, this, Views::SettingsView::ID_BIOS_CGB);
        view_->Bind(wxEVT_BUTTON, &SettingsPresenter::onGbaBiosButtonClick, this, Views::SettingsView::ID_BIOS_GBA);
        view_->Bind(wxEVT_BUTTON, &SettingsPresenter::onOkButtonClick, this, wxID_OK);
        view_->Bind(wxEVT_BUTTON, &SettingsPresenter::onCancelButtonClick, this, wxID_CANCEL);
        view_->Bind(wxEVT_BUTTON, &SettingsPresenter::onApplyButtonClick, this, wxID_APPLY);

        // Input List Events
        view_->dpadList()->Bind(wxEVT_LIST_ITEM_SELECTED, &SettingsPresenter::onDpadListSelected, this);
        view_->dpadList()->Bind(wxEVT_LEFT_DOWN, &SettingsPresenter::onListLeftDown, this);
        view_->dpadList()->Bind(wxEVT_KEY_DOWN, &SettingsPresenter::onNoopKey, this);
        view_->dpadList()->Bind(wxEVT_CHAR, &SettingsPresenter::onNoopKey, this);

        view_->actionList()->Bind(wxEVT_LIST_ITEM_SELECTED, &SettingsPresenter::onActionListSelected, this);
        view_->actionList()->Bind(wxEVT_LEFT_DOWN, &SettingsPresenter::onListLeftDown, this);
        view_->actionList()->Bind(wxEVT_KEY_DOWN, &SettingsPresenter::onNoopKey, this);
        view_->actionList()->Bind(wxEVT_CHAR, &SettingsPresenter::onNoopKey, this);

        // Widget Callback
        view_->inputWidget()->setButtonCallback([this](Input::Button btn) { this->onInputWidgetClick(btn); });

        // Global Key Events
        view_->Bind(wxEVT_CHAR_HOOK, &SettingsPresenter::onSettingsKeyDown, this);
        view_->Bind(wxEVT_KEY_UP, &SettingsPresenter::onSettingsKeyUp, this);

        // Bind KeyUp to children to ensure we catch it when they have focus
        view_->dpadList()->Bind(wxEVT_KEY_UP, &SettingsPresenter::onSettingsKeyUp, this);
        view_->actionList()->Bind(wxEVT_KEY_UP, &SettingsPresenter::onSettingsKeyUp, this);
        view_->inputWidget()->Bind(wxEVT_KEY_UP, &SettingsPresenter::onSettingsKeyUp, this);
        view_->notebook()->Bind(wxEVT_KEY_UP, &SettingsPresenter::onSettingsKeyUp, this);
        view_->inputPanel()->Bind(wxEVT_KEY_UP, &SettingsPresenter::onSettingsKeyUp, this);

        view_->Bind(wxEVT_IDLE, &SettingsPresenter::onIdle, this);

        recordingCallback_ = appModel_.inputManager->bindScoped(
                [this](Input::RecordingEvent event) { this->onRecordingStatusChanged(event); });
    }

    void SettingsPresenter::refreshInputList() {
        auto populateList = [&](wxListCtrl *list, const std::vector<Input::Button> &buttons) {
            list->DeleteAllItems();
            for(size_t i = 0; i < buttons.size(); ++i) {
                Input::Button btn = buttons[i];

                // Get button name
                wxString      name;
                switch(btn) {
                case Input::Button::Up:     name = "Up"; break;
                case Input::Button::Down:   name = "Down"; break;
                case Input::Button::Left:   name = "Left"; break;
                case Input::Button::Right:  name = "Right"; break;
                case Input::Button::A:      name = "A"; break;
                case Input::Button::B:      name = "B"; break;
                case Input::Button::Start:  name = "Start"; break;
                case Input::Button::Select: name = "Select"; break;
                default:                    name = "Unknown"; break;
                }

                // Get binding from InputManager
                wxString bindingStr;

                auto inputs = appModel_.inputManager->getInputsForButton(btn);

                if(inputs.empty()) {
                    bindingStr = "None";
                } else {
                    for(size_t k = 0; k < inputs.size(); ++k) {
                        if(k > 0) {
                            bindingStr += ", ";
                        }
                        bindingStr += Input::getInputDescription(inputs[k]);
                    }
                }

                long itemIndex = list->InsertItem(static_cast<long>(i), name);
                list->SetItem(itemIndex, 1, bindingStr);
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
        view_->inputInstructionLabel()->SetLabel("Select a button from the list or image to change its Input.");

        // Ensure recording is stopped
        appModel_.inputManager->stopRecording();
    }

    void SettingsPresenter::onListLeftDown(wxMouseEvent &event) {
        auto *list = dynamic_cast<wxListCtrl *>(event.GetEventObject());
        if(!list) {
            return;
        }

        int  flags;
        long index = list->HitTest(event.GetPosition(), flags);

        if(index != wxNOT_FOUND && (list->GetItemState(index, wxLIST_STATE_SELECTED) & wxLIST_STATE_SELECTED)) {
            // Clicked on already selected item -> Deselect
            clearSelection();
            return;
        }
        event.Skip();
    }

    void SettingsPresenter::onDpadListSelected(wxListEvent &event) {
        deselectOtherList(view_->actionList());

        long index = event.GetIndex();
        if(index >= 0 && index < (long)dpadButtons_.size()) {
            Input::Button btn = dpadButtons_[index];

            // Start recording
            appModel_.inputManager->startRecording(btn);
        }
    }

    void SettingsPresenter::onActionListSelected(wxListEvent &event) {
        deselectOtherList(view_->dpadList());

        long index = event.GetIndex();
        if(index >= 0 && index < (long)actionButtons_.size()) {
            Input::Button btn = actionButtons_[index];

            // Start recording
            appModel_.inputManager->startRecording(btn);
        }
    }

    void SettingsPresenter::onInputWidgetClick(Input::Button button) {
        // std::cout << "Input Widget Click Event\n";
        auto current = view_->inputWidget()->getSelectedButton();
        if(current.has_value() && current.value() == button) {
            clearSelection();
        } else {
            selectButtonInList(button);
        }
    }

    void SettingsPresenter::selectButtonInList(Input::Button button) {
        auto findAndSelect = [&](wxListCtrl *list, const std::vector<Input::Button> &buttons) -> bool {
            for(size_t i = 0; i < buttons.size(); ++i) {
                if(buttons[i] == button) {
                    auto idx = static_cast<long>(i);
                    list->SetItemState(idx, wxLIST_STATE_SELECTED, wxLIST_STATE_SELECTED);
                    list->EnsureVisible(idx);
                    list->SetFocus();
                    return true;
                }
            }
            return false;
        };

        if(findAndSelect(view_->dpadList(), dpadButtons_)) {
            // Found in DPad, deselect Action
            deselectOtherList(view_->actionList());
        } else if(findAndSelect(view_->actionList(), actionButtons_)) {
            // Found in Action, deselect DPad
            deselectOtherList(view_->dpadList());
        }

        // selectButtonInList implies starting recording for that button
        appModel_.inputManager->startRecording(button);
    }

    void SettingsPresenter::onNoopKey(wxKeyEvent &event) {
        // Intentionally do not Skip() to consume the event
        // and prevent the list control from processing it.
    }

    void SettingsPresenter::updateInputWidgetState() {
        std::vector<Input::Button> allBtns = dpadButtons_;
        allBtns.insert(allBtns.end(), actionButtons_.begin(), actionButtons_.end());

        for(auto btn : allBtns) {
            bool pressed = appModel_.inputManager->isButtonPressed(btn);
            view_->inputWidget()->setButtonPressed(btn, pressed);
        }

        // Highlight the button currently being recorded
        view_->inputWidget()->setSelectedButton(
            appModel_.inputManager->isRecording() ? 
            std::make_optional(appModel_.inputManager->getRecordingButton()) : 
            std::nullopt
        );
    }

    void SettingsPresenter::onSettingsKeyDown(wxKeyEvent &event) {
        if(!view_->isInputTabActive()) {
            event.Skip();
            return;
        }

        if(appModel_.inputManager->isRecording()) {
            if(event.GetKeyCode() == WXK_ESCAPE) {
                // Cancel recording
                clearSelection();
                return;
            } else if(event.GetKeyCode() == WXK_DELETE) {
                // Unbind current button
                if(auto btn = appModel_.inputManager->getRecordingButton(); btn != Input::Button::None) {
                    appModel_.inputManager->unmapButton(btn);
                    refreshInputList();
                    // Re-select the button in the list to keep it highlighted
                    selectButtonInList(btn);
                }
                return;
            }
        }

        auto input   = fromWxKeyEvent(event);
        auto updated = appModel_.inputManager->sendInput(input, true);
        updateInputWidgetState();

        event.Skip();
    }

    void SettingsPresenter::onSettingsKeyUp(wxKeyEvent &event) {
        if(!view_->isInputTabActive()) {
            event.Skip();
            return;
        }

        auto input = fromWxKeyEvent(event);
        appModel_.inputManager->sendInput(input, false);
        updateInputWidgetState();

        event.Skip();
    }

    void SettingsPresenter::show() { view_->Show(true); }

    int  SettingsPresenter::showModal() { return view_->ShowModal(); }

    void SettingsPresenter::browseForBios(wxTextCtrl *pathText, wxStaticText *crcLabel) {
        wxFileDialog dialog(
                view_,
                "Select BIOS File",
                "",
                "",
                "BIOS Files (*.bin;*.rom)|*.bin;*.rom|All files (*.*)|*.*",
                wxFD_OPEN | wxFD_FILE_MUST_EXIST);

        if(dialog.ShowModal() == wxID_OK) {
            wxString path = dialog.GetPath();
            pathText->SetValue(path);
            refreshBiosCrc(path.ToStdString(), crcLabel);
        }
    }

    void SettingsPresenter::refreshBiosCrc(const std::string &path, wxStaticText *crcLabel) {
        if(path.empty()) {
            crcLabel->SetLabel("CRC: (none)");
            return;
        }

        Silver::File *file = Silver::File::openFile(path);
        if(!file) {
            crcLabel->SetLabel("CRC: (file not found)");
            return;
        }

        crcLabel->SetLabel(wxString::Format("CRC: %08X", file->getCRC()));
        delete file;
    }

    void SettingsPresenter::refreshAllBiosCrcs() {
        refreshBiosCrc(appModel_.settings.gb_bios_path, view_->gbBiosCrcLabel());
        refreshBiosCrc(appModel_.settings.cgb_bios_path, view_->cgbBiosCrcLabel());
        refreshBiosCrc(appModel_.settings.gba_bios_path, view_->gbaBiosCrcLabel());
    }

    void SettingsPresenter::onGbBiosButtonClick(wxCommandEvent &event) {
        browseForBios(view_->gbBiosPathText(), view_->gbBiosCrcLabel());
    }

    void SettingsPresenter::onCgbBiosButtonClick(wxCommandEvent &event) {
        browseForBios(view_->cgbBiosPathText(), view_->cgbBiosCrcLabel());
    }

    void SettingsPresenter::onGbaBiosButtonClick(wxCommandEvent &event) {
        browseForBios(view_->gbaBiosPathText(), view_->gbaBiosCrcLabel());
    }

    void SettingsPresenter::onOkButtonClick(wxCommandEvent &event) {
        view_->saveToModel(appModel_.settings);

        // Sync tracker back to settings model for persistence
        appModel_.settings.updateFromInputManager(appModel_.inputManager, appModel_.gamepadManager);

        appModel_.emulator.setBiosPaths(
                appModel_.settings.gb_bios_path,
                appModel_.settings.cgb_bios_path,
                appModel_.settings.gba_bios_path);
        appModel_.emulator.setGbModeOverride(appModel_.settings.device);

        // Apply Audio Device
        if(auto audioManager = appModel_.emulator.audioManager()) {
            std::string deviceName = appModel_.settings.audio_device;
            if(deviceName.empty()) {
                audioManager->set_audio_device(std::nullopt);
            } else {
                auto                               devices = audioManager->get_audio_devices();
                std::optional<Silver::AudioDevice> targetDev;
                for(const auto &dev : devices) {
                    if(dev.name == deviceName) {
                        targetDev = dev;
                        break;
                    }
                }
                audioManager->set_audio_device(targetDev);
            }

            // Apply Volume
            audioManager->set_volume(appModel_.settings.audio_volume);
        }

        if(!appModel_.saveSettings()) {
            LogWarn("SettingsPresenter") << "Could not save settings to file";
        }

        view_->EndModal(wxID_OK);
    }

    void SettingsPresenter::onCancelButtonClick(wxCommandEvent &event) {
        // Revert tracker changes?
        // Tracker was modified live. If we cancel, we should probably reload settings to tracker.
        appModel_.settings.populateInputManager(appModel_.inputManager, appModel_.gamepadManager);
        view_->EndModal(wxID_CANCEL);
    }

    void SettingsPresenter::onApplyButtonClick(wxCommandEvent &event) {
        view_->saveToModel(appModel_.settings);

        // Sync tracker back to settings model for persistence
        appModel_.settings.updateFromInputManager(appModel_.inputManager, appModel_.gamepadManager);

        appModel_.emulator.setBiosPaths(
                appModel_.settings.gb_bios_path,
                appModel_.settings.cgb_bios_path,
                appModel_.settings.gba_bios_path);
        appModel_.emulator.setGbModeOverride(appModel_.settings.device);

        // Apply Audio Device
        if(auto audioManager = appModel_.emulator.audioManager()) {
            std::string deviceName = appModel_.settings.audio_device;
            if(deviceName.empty()) {
                audioManager->set_audio_device(std::nullopt);
            } else {
                auto                               devices = audioManager->get_audio_devices();
                std::optional<Silver::AudioDevice> targetDev;
                for(const auto &dev : devices) {
                    if(dev.name == deviceName) {
                        targetDev = dev;
                        break;
                    }
                }
                audioManager->set_audio_device(targetDev);
            }

            // Apply Volume
            audioManager->set_volume(appModel_.settings.audio_volume);
        }

        if(!appModel_.saveSettings()) {
            wxLogWarning("Could not save settings to file");
        }
    }

    void SettingsPresenter::onIdle(wxIdleEvent &event) {
        // Ensure gamepads are updated even when modal dialog is open
        if(appModel_.gamepadManager) {
            appModel_.gamepadManager->updateGamepads(appModel_.inputManager);
        }

        if(view_->isInputTabActive()) {
            updateInputWidgetState();
        }

        event.RequestMore();
    }

    void SettingsPresenter::onRecordingStatusChanged(Input::RecordingEvent event) {
        refreshInputList();

        if(event.type != Input::EventType::RecordingStopped) {
            view_->inputInstructionLabel()->Hide();
            view_->recordingHintLabel()->Show();
            if(event.data.recordingStarted.button != Input::Button::None) {
                // selectButtonInList calls startRecording, but InputManager::startRecording is idempotent
                selectButtonInList(event.data.recordingStarted.button);
            }
        } else {
            view_->recordingHintLabel()->Hide();
            view_->inputInstructionLabel()->Show();
            clearSelection();
        }
        view_->inputPanel()->Layout();
    }

} // namespace Silver::Presenters
