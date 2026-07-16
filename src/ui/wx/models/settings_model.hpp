#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "ui/common/cfg.hpp"
#include "ui/common/input/gamepad.hpp"
#include "ui/common/input/manager.hpp"

namespace Silver::Models {

    /// GB cartridge emulation mode (only applies to .gb/.gbc ROMs;
    /// .gba ROMs always run on the GBA core regardless).
    enum class Device { Auto, DMG, CGB };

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
        GamepadButton,
        GamepadAxis,
        GamepadHat
    };

    /// Input mapping for a button
    struct InputMapping {
        DeviceType  device_type;
        uint32_t    input_code; // Key code or gamepad button/axis/hat index
        int32_t     extra_code; // Axis direction or Hat direction
        std::string device_guid;

        bool        operator== (const InputMapping &other) const {
            return device_type == other.device_type && input_code == other.input_code && extra_code == other.extra_code
                   && device_guid == other.device_guid;
        }

        bool operator< (const InputMapping &other) const {
            if(device_type != other.device_type)
                return device_type < other.device_type;
            if(input_code != other.input_code)
                return input_code < other.input_code;
            if(extra_code != other.extra_code)
                return extra_code < other.extra_code;
            return device_guid < other.device_guid;
        }
    };

    /// Model representing user settings
    /// No UI dependencies - pure business logic
    class SettingsModel {
    public:
        SettingsModel();
        ~SettingsModel() = default;

        // System settings
        std::string                                        gb_bios_path;
        std::string                                        cgb_bios_path;
        std::string                                        gba_bios_path;
        Device                                             device;

        // Display settings
        float                                              display_scale;
        PlacementStrategy                                  placement;
        bool                                               fullscreen;
        ColorProfile                                       color_profile;
        std::array<Color, 4>                               custom_palette;
        Filter                                             filter;

        // Audio settings
        float                                              audio_volume;
        bool                                               audio_enabled;
        std::string                                        audio_device;
        std::vector<uint8_t>                               disabled_channels;

        std::map<Input::Button, std::vector<InputMapping>> button_mappings;

        // File history
        std::vector<std::string>                           recent_files;
        size_t                                             max_recent_files;

        // Methods
        void                                               addRecentFile(const std::string &path);
        bool                                               loadFromFile(const std::string &path);
        [[nodiscard]] bool                                               saveToFile(const std::string &path) const;
        void populateInputManager(
                std::shared_ptr<Input::InputManager> &inputManager, const std::shared_ptr<GamepadManager>& gamepadManager) const;
        void updateFromInputManager(
                std::shared_ptr<Input::InputManager> &inputManager, const std::shared_ptr<GamepadManager>& gamepadManager);

    private:
        static std::map<Input::Button, std::vector<InputMapping>> defaultButtonMappings();
    };

} // namespace Silver::Models
