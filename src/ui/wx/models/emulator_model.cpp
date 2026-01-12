#include "emulator_model.hpp"

#include <filesystem>

#include "gb_core/core.hpp"

#include "util/file.hpp"

namespace Silver::Models {

    EmulatorModel::EmulatorModel() :
        rom_data_(std::nullopt),
        rom_path_(std::nullopt),
        running_(false),
        paused_(false),
        frame_count_(0),
        fps_(0.0f),
        frame_buffer_(),
        core_(nullptr) {
        audio_manager_ = std::make_shared<AudioManager>();
    }

    bool EmulatorModel::loadRom(const std::string &path, std::vector<uint8_t> &&data) {
        rom_data_ = std::move(data);
        rom_path_ = path;

        // Create File object for Core
        // Note: Silver::File::openFile returns a raw pointer that we should wrap
        auto file = std::shared_ptr<Silver::File>(Silver::File::openFile(path));
        if(!file) {
            return false;
        }

        // Initialize Core
        try {
            core_ = std::make_shared<Silver::Core>(file);
        } catch(...) {
            return false;
        }

        // Initialize Audio
        if(audio_manager_) {
            audio_manager_->set_core(core_);
            audio_manager_->start_audio();
        }

        frame_count_ = 0;
        fps_         = 0.0f;

        // Auto-start
        start();

        return true;
    }

    bool                       EmulatorModel::isRomLoaded() const { return rom_data_.has_value(); }

    std::optional<std::string> EmulatorModel::romName() const {
        if(!rom_path_.has_value()) {
            return std::nullopt;
        }

        std::filesystem::path path(rom_path_.value());
        return path.filename().string();
    }

    void EmulatorModel::start() {
        if(isRomLoaded()) {
            running_ = true;
            paused_  = false;
            if(audio_manager_) {
                audio_manager_->start_audio();
            }
        }
    }

    void EmulatorModel::pause() {
        paused_ = true;
        if(audio_manager_) {
            audio_manager_->stop_audio();
        }
    }

    void EmulatorModel::resume() {
        if(isRomLoaded()) {
            paused_ = false;
            if(audio_manager_) {
                audio_manager_->start_audio();
            }
        }
    }

    void EmulatorModel::stop() {
        running_ = false;
        paused_  = false;
        if(audio_manager_) {
            audio_manager_->stop_audio();
        }
    }

    void EmulatorModel::reset() {
        // Core doesn't support reset yet, so we'd need to recreate it.
        // For now, just reset counters.
        frame_count_ = 0;
        paused_      = false;
        if(isRomLoaded() && core_) {
            // Ideally we would recreate Core here
            // loadRom(rom_path_.value(), std::move(rom_data_.value()));
            // But rom_data_ was moved. We need to reload file.
        }
    }

    const char *EmulatorModel::stateText() const {
        if(!isRomLoaded()) {
            return "No ROM";
        } else if(paused_) {
            return "Paused";
        } else if(running_) {
            return "Running";
        } else {
            return "Ready";
        }
    }

    void EmulatorModel::generateTestPattern(uint32_t width, uint32_t height) {
        frame_buffer_.resize(width * height * 4, 0);

        // Create checkerboard pattern (8x8 squares)
        for(uint32_t y = 0; y < height; ++y) {
            for(uint32_t x = 0; x < width; ++x) {
                size_t offset = (y * width + x) * 4;

                // Checkerboard pattern
                if((x / 8 + y / 8) % 2 == 0) {
                    // White square
                    frame_buffer_[offset]     = 255; // R
                    frame_buffer_[offset + 1] = 255; // G
                    frame_buffer_[offset + 2] = 255; // B
                    frame_buffer_[offset + 3] = 255; // A
                } else {
                    // Gray square
                    frame_buffer_[offset]     = 128; // R
                    frame_buffer_[offset + 1] = 128; // G
                    frame_buffer_[offset + 2] = 128; // B
                    frame_buffer_[offset + 3] = 255; // A
                }
            }
        }
    }

} // namespace Silver::Models