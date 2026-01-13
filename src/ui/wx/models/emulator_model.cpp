#include "emulator_model.hpp"

#include <cstring>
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

    void EmulatorModel::update() {
        if(!running_ || paused_ || !core_) {
            return;
        }

        // Run one frame
        core_->tick_frame();
        frame_count_++;

        // Update buffer
        const auto &pixels = core_->getPixelBuffer();
        if(!pixels.empty()) {
            size_t bytes = pixels.size() * sizeof(Silver::Pixel);
            if(frame_buffer_.size() != bytes) {
                frame_buffer_.resize(bytes);
            }
            std::memcpy(frame_buffer_.data(), pixels.data(), bytes);
        }
    }

} // namespace Silver::Models