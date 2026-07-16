#pragma once

#include "emulator_model.hpp"
#include "settings_model.hpp"
#include "ui/common/input/gamepad.hpp"
#include "ui/common/input/manager.hpp"

namespace Silver::Models {

    /// Top-level application model
    /// Aggregates all sub-models
    class AppModel {
    public:
        AppModel();
        ~AppModel() = default;

        // Sub-models (public for easy access)
        EmulatorModel                                emulator;
        SettingsModel                                settings;
        std::shared_ptr<Silver::Input::InputManager> inputManager;
        std::shared_ptr<Silver::GamepadManager>      gamepadManager;

        // Settings persistence
        bool                                         loadSettings();
        [[nodiscard]] bool                                         saveSettings() const;

    private:
        static std::string getConfigPath();
    };

} // namespace Silver::Models
