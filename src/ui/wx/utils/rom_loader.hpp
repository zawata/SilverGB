#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace Silver {
    namespace utils {

        /// Utility functions for loading ROM files
        class RomLoader {
        public:
            /// Load a ROM file from disk
            /// Returns the ROM data on success, empty vector on failure
            static std::vector<uint8_t>     loadRomFile(const std::string &path, std::string *error_msg = nullptr);

            /// Validate ROM file extension
            static bool                     isValidRomExtension(const std::string &path);

            /// Get supported ROM extensions
            static std::vector<std::string> supportedExtensions();
        };

    } // namespace utils
} // namespace silvergb
