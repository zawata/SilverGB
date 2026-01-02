#include "settings_model.hpp"

#include <algorithm>
#include <fstream>
#include <map>

#include "ui/common/cfg.hpp"

namespace Silver::Models {

    SettingsModel::SettingsModel() :
        bios_path(),
        bios_hash(),
        device(Device::GameBoy),
        display_scale(2.0f),
        fullscreen(false),
        color_profile(ColorProfile::OriginalGameBoy),
        custom_palette({
            Color {155, 188, 15}, // Lightest (greenish-white)
            Color {139, 172, 15}, // Light green
            Color { 48,  98, 48}, // Dark green
            Color { 15,  56, 15}  // Darkest (near black)
    }),
        filter(Filter::None),
        audio_volume(0.8f),
        audio_enabled(true),
        audio_device("default"),
        disabled_channels(),
        key_bindings(defaultKeyBindings()),
        button_mappings(defaultButtonMappings()),
        recent_files(),
        max_recent_files(10) { }

    std::map<std::string, std::string> SettingsModel::defaultKeyBindings() {
        std::map<std::string, std::string> bindings;
        bindings["Up"]     = "W";
        bindings["Down"]   = "S";
        bindings["Left"]   = "A";
        bindings["Right"]  = "D";
        bindings["A"]      = "J";
        bindings["B"]      = "K";
        bindings["Start"]  = "Enter";
        bindings["Select"] = "Space";
        return bindings;
    }

    std::map<EmulatorButton, std::vector<InputMapping>> SettingsModel::defaultButtonMappings() {
        std::map<EmulatorButton, std::vector<InputMapping>> mappings;

        // Default keyboard mappings
        mappings[EmulatorButton::A] = {
            InputMapping {DeviceType::Keyboard, static_cast<uint32_t>('Z')}
        };
        mappings[EmulatorButton::B] = {
            InputMapping {DeviceType::Keyboard, static_cast<uint32_t>('X')}
        };
        mappings[EmulatorButton::Start] = {
            InputMapping {DeviceType::Keyboard, 13}  // Enter (VK_RETURN often 13)
        };
        mappings[EmulatorButton::Select] = {
            InputMapping {DeviceType::Keyboard, 8}  // Backspace (VK_BACK often 8)
        };
        mappings[EmulatorButton::Up] = {
            InputMapping {DeviceType::Keyboard, 315}  // Up arrow (WxWidgets WXK_UP)
        };
        mappings[EmulatorButton::Down] = {
            InputMapping {DeviceType::Keyboard, 317}  // Down arrow (WXK_DOWN)
        };
        mappings[EmulatorButton::Left] = {
            InputMapping {DeviceType::Keyboard, 314}  // Left arrow (WXK_LEFT)
        };
        mappings[EmulatorButton::Right] = {
            InputMapping {DeviceType::Keyboard, 316}  // Right arrow (WXK_RIGHT)
        };

        return mappings;
    }

    void SettingsModel::addRecentFile(const std::string &path) {
        // Remove if already in list
        recent_files.erase(std::remove(recent_files.begin(), recent_files.end(), path), recent_files.end());

        // Add to front
        recent_files.insert(recent_files.begin(), path);

        // Trim to max
        if(recent_files.size() > max_recent_files) {
            recent_files.resize(max_recent_files);
        }
    }

    // Helper functions for conversion
    static std::string buttonToString(EmulatorButton btn) {
        switch(btn) {
            case EmulatorButton::Up: return "Up";
            case EmulatorButton::Down: return "Down";
            case EmulatorButton::Left: return "Left";
            case EmulatorButton::Right: return "Right";
            case EmulatorButton::A: return "A";
            case EmulatorButton::B: return "B";
            case EmulatorButton::Start: return "Start";
            case EmulatorButton::Select: return "Select";
            default: return "Unknown";
        }
    }

    static EmulatorButton stringToButton(const std::string& str) {
        if (str == "Up") return EmulatorButton::Up;
        if (str == "Down") return EmulatorButton::Down;
        if (str == "Left") return EmulatorButton::Left;
        if (str == "Right") return EmulatorButton::Right;
        if (str == "A") return EmulatorButton::A;
        if (str == "B") return EmulatorButton::B;
        if (str == "Start") return EmulatorButton::Start;
        if (str == "Select") return EmulatorButton::Select;
        return EmulatorButton::DPadButtonsStart; // Default/Error
    }

    static Binding::Button toBindingButton(EmulatorButton btn) {
        switch(btn) {
            case EmulatorButton::Up: return Binding::Button::Up;
            case EmulatorButton::Down: return Binding::Button::Down;
            case EmulatorButton::Left: return Binding::Button::Left;
            case EmulatorButton::Right: return Binding::Button::Right;
            case EmulatorButton::A: return Binding::Button::A;
            case EmulatorButton::B: return Binding::Button::B;
            case EmulatorButton::Start: return Binding::Button::Start;
            case EmulatorButton::Select: return Binding::Button::Select;
            default: return Binding::Button::None;
        }
    }

    bool SettingsModel::loadFromFile(const std::string &path) {
        if (!Silver::File::fileExists(path)) return false;

        try {
            std::ifstream i(path);
            nlohmann::json j;
            i >> j;

            // System
            auto emu = j.value("emu", Config_EmulationSettings{});
            bios_path = emu.bios_file;

            auto file = j.value("file", Config_FileSettings{});
            recent_files = file.recent_files;
            
            // Display
            auto display = j.value("display", Config_DisplaySettings{});
            display_scale = (float)display.size;
            
            // Audio
            auto audio = j.value("audio", Config_AudioSettings{});
            audio_volume = (float)audio.volume / 100.0f;
            audio_enabled = audio.enable;
            
            // Input
            auto input = j.value("input", Config_InputSettings{});
            button_mappings.clear();
            for (const auto& [name, mappings] : input.bindings) {
                EmulatorButton btn = stringToButton(name);
                std::vector<InputMapping> modelMappings;
                for (const auto& cfgMap : mappings) {
                    InputMapping im;
                    im.device_type = (cfgMap.type == 0) ? DeviceType::Keyboard : DeviceType::Gamepad;
                    im.input_code = (uint32_t)cfgMap.code;
                    modelMappings.push_back(im);
                }
                button_mappings[btn] = modelMappings;
            }

            if (button_mappings.empty()) {
                button_mappings = defaultButtonMappings();
            }
        } catch (...) {
            return false;
        }

        return true;
    }

    bool SettingsModel::saveToFile(const std::string &path) const {
        try {
            nlohmann::json j;

            // System
            Config_EmulationSettings emu;
            emu.bios_file = bios_path;
            j["emu"] = emu;

            Config_FileSettings file;
            file.recent_files = recent_files;
            j["file"] = file;
            
            // Display
            Config_DisplaySettings display;
            display.size = (unsigned int)display_scale;
            j["display"] = display;
            
            // Audio
            Config_AudioSettings audio;
            audio.volume = (int)(audio_volume * 100.0f);
            audio.enable = audio_enabled;
            j["audio"] = audio;
            
            // Input
            Config_InputSettings input;
            for (const auto& [btn, mappings] : button_mappings) {
                std::string name = buttonToString(btn);
                std::vector<Config_InputMapping> cfgMappings;
                for (const auto& im : mappings) {
                    Config_InputMapping cm;
                    cm.type = (im.device_type == DeviceType::Keyboard) ? 0 : 1;
                    cm.code = (int)im.input_code;
                    cm.extra = 0; // Not used yet
                    cfgMappings.push_back(cm);
                }
                input.bindings[name] = cfgMappings;
            }
            j["input"] = input;

            std::ofstream o(path);
            o << std::setw(4) << j << std::endl;
        } catch (...) {
            return false;
        }
        return true;
    }

    void SettingsModel::populateTracker(Binding::Tracker& tracker) const {
        tracker.clear();
        
        for (const auto& [btn, mappings] : button_mappings) {
            Binding::Button bindBtn = toBindingButton(btn);
            if (bindBtn == Binding::Button::None) continue;

            for (const auto& im : mappings) {
                if (im.device_type == DeviceType::Keyboard) {
                    tracker.mapButton(Binding::makeKeyboardInput((int)im.input_code), bindBtn);
                } else {
                    // Assuming Gamepad Button for now
                    tracker.mapButton(Binding::makeGamepadButtonInput(0, (int)im.input_code), bindBtn);
                }
            }
        }
    }

} // namespace Silver::Models
