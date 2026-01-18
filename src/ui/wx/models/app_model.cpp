#include "app_model.hpp"

#include <cstdlib>
#include <filesystem>

#ifdef _WIN32
#include <shlobj.h>
#include <windows.h>
#else
#include <pwd.h>
#include <unistd.h>
#endif

namespace Silver::Models {

    AppModel::AppModel() :
        emulator(),
        settings(),
        gamepadManager(std::make_shared<Silver::GamepadManager>()),
        inputManager(std::make_shared<Silver::Input::InputManager>()) { }

    std::string AppModel::getConfigPath() {
        std::string config_dir;

#ifdef _WIN32
        // Windows: Use APPDATA
        char  *appdata = nullptr;
        size_t len     = 0;
        if(_dupenv_s(&appdata, &len, "APPDATA") == 0 && appdata != nullptr) {
            config_dir = appdata;
            free(appdata);
        }
#elif __APPLE__
        // macOS: Use ~/Library/Application Support
        const char *home = getenv("HOME");
        if(home) {
            config_dir = std::string(home) + "/Library/Application Support";
        }
#else
        // Linux: Use XDG_CONFIG_HOME or ~/.config
        const char *xdg_config = getenv("XDG_CONFIG_HOME");
        if(xdg_config) {
            config_dir = xdg_config;
        } else {
            const char *home = getenv("HOME");
            if(home) {
                config_dir = std::string(home) + "/.config";
            }
        }
#endif

        if(!config_dir.empty()) {
            return config_dir + "/silver-emulator";
        }

        return "";
    }

    bool AppModel::loadSettings() {
        std::string config_path = getConfigPath();
        if(config_path.empty()) {
            return false;
        }

        std::filesystem::path settings_path = std::filesystem::path(config_path) / "settings.json";

        if(!std::filesystem::exists(settings_path)) {
            LogInfo("AppModel") << "Settings file does not exist: " << settings_path.string();

            // Populate tracker with defaults if no file exists
            settings.populateInputManager(inputManager, gamepadManager);
            return false;
        }

        bool result = settings.loadFromFile(settings_path.string());
        if(result) {
            settings.populateInputManager(inputManager, gamepadManager);
        }
        return result;
    }

    bool AppModel::saveSettings() const {
        std::string config_path = getConfigPath();
        if(config_path.empty()) {
            return false;
        }

        // Create config directory if it doesn't exist
        std::filesystem::path config_dir(config_path);
        if(!std::filesystem::exists(config_dir)) {
            std::error_code ec;
            std::filesystem::create_directories(config_dir, ec);
            if(ec) {
                return false;
            }
        }

        std::filesystem::path settings_path = config_dir / "settings.json";
        return settings.saveToFile(settings_path.string());
    }

} // namespace Silver::Models
