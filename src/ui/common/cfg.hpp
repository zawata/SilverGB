#pragma once

#include <fstream>
#include <iomanip>
#include <map>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#include "util/file.hpp"

struct Config_FileSettings {
    // abs path
    std::string              recent_dir   = "";
    // abs path + filename
    std::vector<std::string> recent_files = {};
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Config_FileSettings, recent_dir, recent_files)

enum class PlacementStrategy {
    Static,
    AutoFit,
    Stretch
};

NLOHMANN_JSON_SERIALIZE_ENUM(PlacementStrategy, {
                                                    {PlacementStrategy::Static, "static"},
                                                    {PlacementStrategy::AutoFit, "auto_fit"},
                                                    {PlacementStrategy::Stretch, "stretch"},
                                                })

struct Config_DisplaySettings {
    // greater than zero
    unsigned int      size      = 2;
    PlacementStrategy placement = PlacementStrategy::Static;
    float             scale     = 1.0f;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Config_DisplaySettings, size, placement, scale)

struct Config_EmulationSettings {
    // abs path + filename
    std::string gb_bios_file      = "";
    std::string cgb_bios_file     = "";
    std::string gba_bios_file     = "";
    // GB cartridge mode: "auto" (header sniff), "dmg", or "cgb".
    std::string gb_mode           = "auto";
    bool        enable_frame_skip = false;
    int         frame_skip        = 0;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Config_EmulationSettings, gb_bios_file, cgb_bios_file, gba_bios_file, gb_mode, enable_frame_skip, frame_skip)

struct Config_AudioSettings {
    bool        enable = true;
    int         volume = 100;
    std::string device = "";
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Config_AudioSettings, enable, volume, device)

struct Config_InputMapping {
    int         type; // 0=Keyboard, 1=Gamepad
    int64_t     code; // scanCode or button/axis index
    int         extra; // axis/hat direction or device index
    std::string guid = "";
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Config_InputMapping, type, code, extra, guid)

struct Config_ButtonBinding {
    std::string name;
    std::vector<Config_InputMapping> mappings;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Config_ButtonBinding, name, mappings)

struct Config_InputSettings {
    std::vector<Config_ButtonBinding> bindings;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Config_InputSettings, bindings)

struct Config_DebugSettings {
    bool enable_debug_mode = false;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Config_DebugSettings, enable_debug_mode)