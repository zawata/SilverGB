#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "ui/common/audio/audio.hpp"

namespace Silver {
    class File;
}

namespace Silver::Models {

    /// Model representing emulator state and lifecycle
    /// No UI dependencies - pure business logic
    class EmulatorModel {
    public:
        EmulatorModel();
        ~EmulatorModel() = default;

        // ROM management
        bool                                   loadRom(const std::string &path, std::vector<uint8_t> &&data);
        bool                                   isRomLoaded() const;
        std::optional<std::string>             romName() const;

        // Emulator lifecycle control
        void                                   start();
        void                                   pause();
        void                                   resume();
        void                                   stop();
        void                                   reset();

        // State queries
        bool                                   isRunning() const { return running_; }
        bool                                   isPaused() const { return paused_; }
        uint64_t                               frameCount() const { return frame_count_; }
        float                                  fps() const { return fps_; }
        const char                            *stateText() const;

        // Main loop
        void                                   update();

        // Graphics data access
        const std::vector<uint8_t>            &frameBuffer() const { return frame_buffer_; }

        // Sub-systems
        std::shared_ptr<AudioManager>          audioManager() const { return audio_manager_; }
        std::shared_ptr<Silver::IEmulatorCore> core() const { return core_; }

    private:
        std::shared_ptr<Silver::IEmulatorCore> instantiateCoreForPath(
                const std::string &path, const std::shared_ptr<Silver::File> &file);

        std::optional<std::vector<uint8_t>>    rom_data_;
        std::optional<std::string>             rom_path_;

        // Runtime state
        bool                                   running_;
        bool                                   paused_;
        uint64_t                               frame_count_;
        float                                  fps_;

        // Graphics data
        std::vector<uint8_t>                   frame_buffer_;

        // Backend
        std::shared_ptr<Silver::IEmulatorCore> core_;
        std::shared_ptr<AudioManager>          audio_manager_;
    };

} // namespace Silver::Models
