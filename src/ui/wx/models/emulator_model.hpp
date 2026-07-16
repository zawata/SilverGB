#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "util/event_emitter.hpp"

#include "models/settings_model.hpp"
#include "ui/common/audio/audio.hpp"

namespace Silver {
    class File;
}

namespace Silver::Models {

    enum class DeviceKind { None, GB, CGB, GBA };

    enum class EmulatorEventType {
        RomLoaded,
        Started,
        Paused,
        Resumed,
        Stopped,
        Reset,
    };

    struct EmulatorEvent {
        EmulatorEventType type;
    };

    /// Model representing emulator state and lifecycle.
    /// Emits EmulatorEvent on state transitions so presenters can refresh
    /// derived view state without manual updateView() calls at every call site.
    class EmulatorModel: public Silver::Util::EventEmitter<EmulatorEvent> {
    public:
        EmulatorModel();
        ~EmulatorModel() = default;

        // Configure which BIOS files to feed newly-instantiated cores.
        // Empty strings disable the bootrom for that device.
        void                                   setBiosPaths(
                                                 std::string gb_bios_path, std::string cgb_bios_path, std::string gba_bios_path);

        // Override the CGB-flag sniff on .gb/.gbc ROMs. Device::Auto = sniff the header.
        void                                   setGbModeOverride(Device mode);

        // ROM management
        bool                                   loadRom(const std::string &path, std::vector<uint8_t> &&data);
        [[nodiscard]] bool                                   isRomLoaded() const;
        [[nodiscard]] std::optional<std::string>             romName() const;

        // Emulator lifecycle control
        void                                   start();
        void                                   pause();
        void                                   resume();
        void                                   stop();
        void                                   reset();

        // State queries
        [[nodiscard]] bool                                   isRunning() const { return running_; }
        [[nodiscard]] bool                                   isPaused() const { return paused_; }
        [[nodiscard]] uint64_t                               frameCount() const { return frame_count_; }
        [[nodiscard]] float                                  fps() const { return fps_; }
        [[nodiscard]] const char                            *stateText() const;
        [[nodiscard]] DeviceKind                             currentDeviceKind() const { return device_kind_; }

        // Main loop
        void                                   update();

        // Graphics data access
        [[nodiscard]] const std::vector<uint8_t>            &frameBuffer() const { return frame_buffer_; }

        // Sub-systems
        [[nodiscard]] std::shared_ptr<AudioManager>          audioManager() const { return audio_manager_; }
        [[nodiscard]] std::shared_ptr<Silver::IEmulatorCore> core() const { return core_; }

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

        // BIOS paths used when instantiating cores.
        std::string                            gb_bios_path_;
        std::string                            cgb_bios_path_;
        std::string                            gba_bios_path_;

        Device                                 gb_mode_override_ = Device::Auto;
        DeviceKind                             device_kind_      = DeviceKind::None;
    };

} // namespace Silver::Models
