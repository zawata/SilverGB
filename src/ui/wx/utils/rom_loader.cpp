#include "rom_loader.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>

namespace Silver {
    namespace utils {

        std::vector<uint8_t> RomLoader::loadRomFile(const std::string &path, std::string *error_msg) {
            std::ifstream file(path, std::ios::binary | std::ios::ate);

            if(!file.is_open()) {
                if(error_msg) {
                    *error_msg = "Failed to open file: " + path;
                }
                return {};
            }

            auto size = file.tellg();
            if(size <= 0) {
                if(error_msg) {
                    *error_msg = "File is empty or cannot determine size";
                }
                return {};
            }

            file.seekg(0, std::ios::beg);
            std::vector<uint8_t> data(static_cast<size_t>(size));

            if(!file.read(reinterpret_cast<char *>(data.data()), size)) {
                if(error_msg) {
                    *error_msg = "Failed to read file data";
                }
                return {};
            }

            return data;
        }

        bool RomLoader::isValidRomExtension(const std::string &path) {
            std::filesystem::path file_path(path);
            std::string           ext = file_path.extension().string();

            // Convert to lowercase for case-insensitive comparison
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

            auto extensions = supportedExtensions();
            return std::find(extensions.begin(), extensions.end(), ext) != extensions.end();
        }

        std::vector<std::string> RomLoader::supportedExtensions() {
            return {
                ".gb",  // Game Boy
                ".gbc", // Game Boy Color
                ".gba", // Game Boy Advance
                ".zip", // Compressed ROMs
                ".gz"   // Compressed ROMs
            };
        }

    } // namespace utils
} // namespace silvergb
