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
        audio_device(""),
        disabled_channels(),
        button_mappings(defaultButtonMappings()),
        recent_files(),
        max_recent_files(10) { }

    std::map<Input::Button, std::vector<InputMapping>> SettingsModel::defaultButtonMappings() {
        std::map<Input::Button, std::vector<InputMapping>> mappings;

        // Default keyboard mappings
        mappings[Input::Button::A] = {
            InputMapping {DeviceType::Keyboard, static_cast<uint32_t>('Z')}
        };
        mappings[Input::Button::B] = {
            InputMapping {DeviceType::Keyboard, static_cast<uint32_t>('X')}
        };
        mappings[Input::Button::Start] = {
            InputMapping {DeviceType::Keyboard, 13}  // Enter (VK_RETURN often 13)
        };
        mappings[Input::Button::Select] = {
            InputMapping {DeviceType::Keyboard, 8}  // Backspace (VK_BACK often 8)
        };
        mappings[Input::Button::Up] = {
            InputMapping {DeviceType::Keyboard, 315}  // Up arrow (WxWidgets WXK_UP)
        };
        mappings[Input::Button::Down] = {
            InputMapping {DeviceType::Keyboard, 317}  // Down arrow (WXK_DOWN)
        };
        mappings[Input::Button::Left] = {
            InputMapping {DeviceType::Keyboard, 314}  // Left arrow (WXK_LEFT)
        };
        mappings[Input::Button::Right] = {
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
    static std::string buttonToString(Input::Button btn) {
        switch(btn) {
        case Input::Button::Up:     return "Up";
        case Input::Button::Down:   return "Down";
        case Input::Button::Left:   return "Left";
        case Input::Button::Right:  return "Right";
        case Input::Button::A:      return "A";
        case Input::Button::B:      return "B";
        case Input::Button::Start:  return "Start";
        case Input::Button::Select: return "Select";
        default:                    return "Unknown";
        }
    }

    static Input::Button stringToButton(const std::string &str) {
        if(str == "Up") {
            return Input::Button::Up;
        }
        if(str == "Down") {
            return Input::Button::Down;
        }
        if(str == "Left") {
            return Input::Button::Left;
        }
        if(str == "Right") {
            return Input::Button::Right;
        }
        if(str == "A") {
            return Input::Button::A;
        }
        if(str == "B") {
            return Input::Button::B;
        }
        if(str == "Start") {
            return Input::Button::Start;
        }
        if(str == "Select") {
            return Input::Button::Select;
        }
        return Input::Button::None; // Default/Error
    }

    bool SettingsModel::loadFromFile(const std::string &path) {
        if(!Silver::File::fileExists(path)) {
            return false;
        }

        try {
            std::ifstream  i(path);
            nlohmann::json j;
            i >> j;

            // System
            auto emu      = j.value("emu", Config_EmulationSettings {});
            bios_path     = emu.bios_file;

            auto file     = j.value("file", Config_FileSettings {});
            recent_files  = file.recent_files;

            // Display
            auto display  = j.value("display", Config_DisplaySettings {});
            display_scale = (float)display.size;

            // Audio
            auto audio    = j.value("audio", Config_AudioSettings {});
            audio_volume  = (float)audio.volume / 100.0f;
            audio_enabled = audio.enable;
            audio_device  = audio.device;

            // Input
            auto input    = j.value("input", Config_InputSettings {});
            button_mappings.clear();
            for(const auto &[name, mappings] : input.bindings) {
                Input::Button             btn = stringToButton(name);
                std::vector<InputMapping> modelMappings;
                for(const auto &cfgMap : mappings) {
                    InputMapping im {
                        .device_type = (cfgMap.type == 0) ? DeviceType::Keyboard : DeviceType::Gamepad,
                        .input_code  = (uint32_t)cfgMap.code};
                    modelMappings.push_back(im);
                }
                button_mappings[btn] = modelMappings;
            }

            if(button_mappings.empty()) {
                button_mappings = defaultButtonMappings();
            }
        } catch(...) {
            return false;
        }

        return true;
    }

    bool SettingsModel::saveToFile(const std::string &path) const {
        try {
            nlohmann::json           j;

            // System
            Config_EmulationSettings emu;
            emu.bios_file = bios_path;
            j["emu"]      = emu;

            Config_FileSettings file;
            file.recent_files = recent_files;
            j["file"]         = file;

            // Display
            Config_DisplaySettings display;
            display.size = (unsigned int)display_scale;
            j["display"] = display;

            // Audio
            Config_AudioSettings audio;
            audio.volume = (int)(audio_volume * 100.0f);
            audio.enable = audio_enabled;
            audio.device = audio_device;
            j["audio"]   = audio;

            // Input
            Config_InputSettings input;
            for(const auto &[btn, mappings] : button_mappings) {
                std::string                      name = buttonToString(btn);
                std::vector<Config_InputMapping> cfgMappings;
                for(const auto &im : mappings) {
                    Config_InputMapping cm {
                        .type  = (im.device_type == DeviceType::Keyboard) ? 0 : 1,
                        .code  = (int)im.input_code,
                        .extra = 0 // Not used yet
                    };
                    cfgMappings.push_back(cm);
                }
                input.bindings[name] = cfgMappings;
            }
            j["input"] = input;

            std::ofstream o(path);
            o << std::setw(4) << j << std::endl;
        } catch(...) {
            return false;
        }
        return true;
    }

    void SettingsModel::populateInputManager(std::shared_ptr<Input::InputManager> &inputManager) const {
        inputManager->clear();

        for(const auto &[btn, mappings] : button_mappings) {
            if(btn == Input::Button::None) {
                continue;
            }

            for(const auto &im : mappings) {
                if(im.device_type == DeviceType::Keyboard) {
                    inputManager->mapButton(Input::makeKeyboardInput((int)im.input_code), btn);
                } else {
                    // Assuming Gamepad Button for now
                    inputManager->mapButton(Input::makeGamepadButtonInput(0, (int)im.input_code), btn);
                }
            }
        }
    }

    void SettingsModel::updateFromInputManager(std::shared_ptr<Input::InputManager> &inputManager) {
        button_mappings.clear();

        std::vector<Input::Button> buttons
                = {Input::Button::Up,
                   Input::Button::Down,
                   Input::Button::Left,
                   Input::Button::Right,
                   Input::Button::A,
                   Input::Button::B,
                   Input::Button::Start,
                   Input::Button::Select};

        for(auto btn : buttons) {
            auto                      inputs = inputManager->getInputsForButton(btn);

            std::vector<InputMapping> mappings;
            for(const auto &input : inputs) {
                if(input.isKeyboard()) {
                    InputMapping im {.device_type = DeviceType::Keyboard, .input_code = (uint32_t)input.inputIdx()};
                    mappings.push_back(im);
                } else if(input.isGamepad()) {
                    // Only map simpler gamepad button inputs back for now to match existing persistence schema
                    if(input.gamepadType() == Input::GamepadInputType::Button) {
                        InputMapping im {.device_type = DeviceType::Gamepad, .input_code = (uint32_t)input.inputIdx()};
                        mappings.push_back(im);
                    }
                }
            }
            if(!mappings.empty()) {
                button_mappings[btn] = mappings;
            }
        }
    }

} // namespace Silver::Models
