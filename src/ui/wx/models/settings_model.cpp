#include "settings_model.hpp"

#include <algorithm>
#include <fstream>
#include <map>

#include "ui/common/cfg.hpp"

namespace Silver::Models {

    SettingsModel::SettingsModel() :
        gb_bios_path(),
        cgb_bios_path(),
        gba_bios_path(),
        device(Device::Auto),
        display_scale(2.0f),
        placement(PlacementStrategy::Static),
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
        disabled_channels(),
        button_mappings(defaultButtonMappings()),
        recent_files(),
        max_recent_files(10) { }

    std::map<Input::Button, std::vector<InputMapping>> SettingsModel::defaultButtonMappings() {
        std::map<Input::Button, std::vector<InputMapping>> mappings;

        // Default keyboard mappings
        mappings[Input::Button::A] = {
            InputMapping {DeviceType::Keyboard, static_cast<uint32_t>('Z'), 0, ""}
        };
        mappings[Input::Button::B] = {
            InputMapping {DeviceType::Keyboard, static_cast<uint32_t>('X'), 0, ""}
        };
        mappings[Input::Button::Start] = {
            InputMapping {DeviceType::Keyboard, 13, 0, ""}  // Enter (VK_RETURN often 13)
        };
        mappings[Input::Button::Select] = {
            InputMapping {DeviceType::Keyboard, 8, 0, ""}  // Backspace (VK_BACK often 8)
        };
        mappings[Input::Button::Up] = {
            InputMapping {DeviceType::Keyboard, 315, 0, ""}  // Up arrow (WxWidgets WXK_UP)
        };
        mappings[Input::Button::Down] = {
            InputMapping {DeviceType::Keyboard, 317, 0, ""}  // Down arrow (WXK_DOWN)
        };
        mappings[Input::Button::Left] = {
            InputMapping {DeviceType::Keyboard, 314, 0, ""}  // Left arrow (WXK_LEFT)
        };
        mappings[Input::Button::Right] = {
            InputMapping {DeviceType::Keyboard, 316, 0, ""}  // Right arrow (WXK_RIGHT)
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
            gb_bios_path  = emu.gb_bios_file;
            cgb_bios_path = emu.cgb_bios_file;
            gba_bios_path = emu.gba_bios_file;
            if(emu.gb_mode == "dmg") {
                device = Device::DMG;
            } else if(emu.gb_mode == "cgb") {
                device = Device::CGB;
            } else {
                device = Device::Auto;
            }

            auto file     = j.value("file", Config_FileSettings {});
            recent_files  = file.recent_files;

            // Display
            auto display  = j.value("display", Config_DisplaySettings {});
            display_scale = display.scale;
            placement     = display.placement;

            // Audio
            auto audio    = j.value("audio", Config_AudioSettings {});
            audio_volume  = (float)audio.volume / 100.0f;
            audio_enabled = audio.enable;
            audio_device  = audio.device;

            // Input
            auto input    = j.value("input", Config_InputSettings {});
            button_mappings.clear();
            for(const auto &binding : input.bindings) {
                Input::Button             btn = stringToButton(binding.name);
                std::vector<InputMapping> modelMappings;
                for(const auto &cfgMap : binding.mappings) {
                    DeviceType dt = DeviceType::Keyboard;
                    if(cfgMap.type == 1) {
                        dt = DeviceType::GamepadButton;
                    } else if(cfgMap.type == 2) {
                        dt = DeviceType::GamepadAxis;
                    } else if(cfgMap.type == 3) {
                        dt = DeviceType::GamepadHat;
                    }

                    InputMapping im {
                        .device_type = dt,
                        .input_code  = (uint32_t)cfgMap.code,
                        .extra_code  = (int32_t)cfgMap.extra,
                        .device_guid = cfgMap.guid};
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

        LogInfo("SettingsModel") << "Loaded settings from file: " << path;

        return true;
    }

    bool SettingsModel::saveToFile(const std::string &path) const {
        try {
            nlohmann::json           j;

            // System
            Config_EmulationSettings emu;
            emu.gb_bios_file  = gb_bios_path;
            emu.cgb_bios_file = cgb_bios_path;
            emu.gba_bios_file = gba_bios_path;
            switch(device) {
            case Device::DMG:  emu.gb_mode = "dmg"; break;
            case Device::CGB:  emu.gb_mode = "cgb"; break;
            case Device::Auto: emu.gb_mode = "auto"; break;
            }
            j["emu"] = emu;

            Config_FileSettings file;
            file.recent_files = recent_files;
            j["file"]         = file;

            // Display
            Config_DisplaySettings display;
            display.scale     = display_scale;
            display.placement = placement;
            j["display"]      = display;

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

                // Sort mappings for stable output (using a local copy since this method is const)
                std::vector<InputMapping>        sortedMappings = mappings;
                std::sort(sortedMappings.begin(), sortedMappings.end());

                for(const auto &im : sortedMappings) {
                    int type = 0;
                    if(im.device_type == DeviceType::GamepadButton) {
                        type = 1;
                    } else if(im.device_type == DeviceType::GamepadAxis) {
                        type = 2;
                    } else if(im.device_type == DeviceType::GamepadHat) {
                        type = 3;
                    }

                    Config_InputMapping cm {
                        .type  = type,
                        .code  = (int64_t)im.input_code,
                        .extra = (int)im.extra_code,
                        .guid  = im.device_guid};
                    cfgMappings.push_back(cm);
                }
                input.bindings.push_back({name, cfgMappings});
            }
            j["input"] = input;

            std::ofstream o(path);
            o << std::setw(4) << j << std::endl;
        } catch(...) {
            return false;
        }

        LogInfo("SettingsModel") << "Saved settings to file: " << path;
        return true;
    }

    void SettingsModel::populateInputManager(
            std::shared_ptr<Input::InputManager> &inputManager, const std::shared_ptr<GamepadManager>& gamepadManager) const {
        inputManager->clear();

        for(const auto &[btn, mappings] : button_mappings) {
            if(btn == Input::Button::None) {
                continue;
            }

            for(const auto &im : mappings) {
                if(im.device_type == DeviceType::Keyboard) {
                    inputManager->mapButton(Input::makeKeyboardInput((int)im.input_code), btn);
                } else if(gamepadManager) {
                    // Resolve GUID to ID
                    auto deviceId = gamepadManager->getIdForGuid(im.device_guid);
                    if(!deviceId.has_value()) {
                        continue;
                    }
                    int id = deviceId.value();

                    if(im.device_type == DeviceType::GamepadButton) {
                        inputManager->mapButton(Input::makeGamepadButtonInput(id, (int)im.input_code), btn);
                    } else if(im.device_type == DeviceType::GamepadAxis) {
                        inputManager->mapButton(
                                Input::makeGamepadAxisInput(
                                        id, (int)im.input_code, (Input::AxisDirection)im.extra_code),
                                btn);
                    } else if(im.device_type == DeviceType::GamepadHat) {
                        inputManager->mapButton(
                                Input::makeGamepadHatInput(id, (int)im.input_code, (Input::HatDirection)im.extra_code),
                                btn);
                    }
                }
            }
        }
    }

    void SettingsModel::updateFromInputManager(
            std::shared_ptr<Input::InputManager> &inputManager, const std::shared_ptr<GamepadManager>& gamepadManager) {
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
                    InputMapping im {
                        .device_type = DeviceType::Keyboard,
                        .input_code  = (uint32_t)input.inputIdx(),
                        .extra_code  = 0,
                        .device_guid = ""};
                    mappings.push_back(im);
                } else if(input.isGamepad() && gamepadManager) {
                    std::string guid = gamepadManager->getGuidForId(input.deviceIdx());
                    auto        type = input.gamepadType();
                    if(type == Input::GamepadInputType::Button) {
                        InputMapping im {
                            .device_type = DeviceType::GamepadButton,
                            .input_code  = (uint32_t)input.inputIdx(),
                            .extra_code  = 0,
                            .device_guid = guid};
                        mappings.push_back(im);
                    } else if(type == Input::GamepadInputType::Axis) {
                        InputMapping im {
                            .device_type = DeviceType::GamepadAxis,
                            .input_code  = (uint32_t)input.inputIdx(),
                            .extra_code  = (int32_t)input.direction(),
                            .device_guid = guid};
                        mappings.push_back(im);
                    } else if(type == Input::GamepadInputType::Hat) {
                        InputMapping im {
                            .device_type = DeviceType::GamepadHat,
                            .input_code  = (uint32_t)input.inputIdx(),
                            .extra_code  = (int32_t)input.direction(),
                            .device_guid = guid};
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
