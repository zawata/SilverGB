#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "ui/common/binding.hpp"

namespace Silver::Models {

    /// Device type for emulation
    enum class Device { GameBoy, GameBoyColor, GameBoyAdvance };

    /// Color profile for display
    enum class ColorProfile { OriginalGameBoy, GameBoyColor, Custom };

    /// Display filter type
    enum class Filter { None, NearestNeighbor, Bilinear, Scale2x };

    /// RGB Color
    struct Color {
        uint8_t r;
        uint8_t g;
        uint8_t b;

        bool    operator== (const Color &other) const { return r == other.r && g == other.g && b == other.b; }
    };

    /// Input device type
    enum class DeviceType {
        Keyboard,
        Gamepad // Can be extended with gamepad ID if needed
    };

    /// Input mapping for a button
    struct InputMapping {
        DeviceType device_type;
        uint32_t   input_code; // Key code or gamepad button

        bool       operator== (const InputMapping &other) const {
            return device_type == other.device_type && input_code == other.input_code;
        }
    };

    /// Emulator button
    enum class EmulatorButton {
        DPadButtonsStart = 0,
        Up               = 0,
        Down             = 1,
        Left             = 2,
        Right            = 3,
        DPadButtonsEnd   = 4,
        A                = 4,
        B                = 5,
        Start            = 6,
        Select           = 7
    };

    /// Model representing user settings
    /// No UI dependencies - pure business logic
    class SettingsModel {
    public:
        SettingsModel();
        ~SettingsModel() = default;

        // System settings
        std::string                                         bios_path;
        std::string                                         bios_hash;
        Device                                              device;

        // Display settings
        float                                               display_scale;
        bool                                                fullscreen;
        ColorProfile                                        color_profile;
        std::array<Color, 4>                                custom_palette;
        Filter                                              filter;

        // Audio settings
        float                                               audio_volume;
        bool                                                audio_enabled;
        std::string                                         audio_device;
        std::vector<uint8_t>                                disabled_channels;

        // Input settings (legacy and new)
        std::map<std::string, std::string>                  key_bindings; // Legacy
        std::map<EmulatorButton, std::vector<InputMapping>> button_mappings;

        // File history
        std::vector<std::string>                            recent_files;
        size_t                                              max_recent_files;

        // Methods
        void                                                addRecentFile(const std::string &path);
        bool                                                loadFromFile(const std::string &path);
        bool                                                saveToFile(const std::string &path) const;
        void                                                populateTracker(Binding::Tracker& tracker) const;

    private:
        static std::map<std::string, std::string>                  defaultKeyBindings();
        static std::map<EmulatorButton, std::vector<InputMapping>> defaultButtonMappings();
    };

} // namespace Silver::Models
