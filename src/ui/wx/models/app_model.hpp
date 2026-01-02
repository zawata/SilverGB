#pragma once

#include <memory>

#include "emulator_model.hpp"
#include "settings_model.hpp"
#include "ui/common/binding.hpp"

namespace Silver::Models {

    /// Top-level application model
    /// Aggregates all sub-models
    class AppModel {
    public:
        AppModel();
        ~AppModel() = default;

        // Sub-models (public for easy access)
        EmulatorModel           emulator;
        SettingsModel           settings;
        Silver::Binding::Tracker tracker;

        // Settings persistence
        bool          loadSettings();
        bool          saveSettings() const;

    private:
        static std::string getConfigPath();
    };

} // namespace Silver::Models
