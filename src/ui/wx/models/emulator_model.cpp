#include "emulator_model.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <filesystem>

#include "util/file.hpp"

#include "core_instantiator.hpp"

namespace Silver::Models {

    std::shared_ptr<Silver::IEmulatorCore> EmulatorModel::instantiateCoreForPath(
            const std::string &path, const std::shared_ptr<Silver::File> &file) {
        std::filesystem::path p(path);
        std::string           ext = p.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });

        if(ext == ".gba") {
            device_kind_ = DeviceKind::GBA;
            return create_gameboy_advance_core(file, gba_bios_path_);
        }
        if(ext == ".gb" || ext == ".gbc") {
            bool is_cgb = false;
            switch(gb_mode_override_) {
            case Device::DMG: is_cgb = false; break;
            case Device::CGB: is_cgb = true; break;
            case Device::Auto:
                // CGB flag lives at ROM header 0x143: 0x80 (CGB-compatible) or 0xC0 (CGB-only).
                if(file && file->getSize() >= 0x150) {
                    uint8_t cgb_flag = file->getByte(0x143);
                    is_cgb           = (cgb_flag == 0x80) || (cgb_flag == 0xC0);
                }
                break;
            }
            device_kind_ = is_cgb ? DeviceKind::CGB : DeviceKind::GB;
            return create_gameboy_core(file, is_cgb ? cgb_bios_path_ : gb_bios_path_, is_cgb);
        }
        device_kind_ = DeviceKind::None;
        return nullptr;
    }

    void EmulatorModel::setBiosPaths(
            std::string gb_bios_path, std::string cgb_bios_path, std::string gba_bios_path) {
        gb_bios_path_  = std::move(gb_bios_path);
        cgb_bios_path_ = std::move(cgb_bios_path);
        gba_bios_path_ = std::move(gba_bios_path);
    }

    void EmulatorModel::setGbModeOverride(Device mode) {
        gb_mode_override_ = mode;
    }

    EmulatorModel::EmulatorModel() :
        rom_data_(std::nullopt),
        rom_path_(std::nullopt),
        running_(false),
        paused_(false),
        frame_count_(0),
        fps_(0.0f),
        frame_buffer_(),
        core_(nullptr),
        gb_bios_path_(),
        cgb_bios_path_(),
        gba_bios_path_() {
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
            core_ = instantiateCoreForPath(path, file);
        } catch(...) {
            return false;
        }
        if(!core_) {
            return false;
        }

        // Initialize Audio
        if(audio_manager_) {
            audio_manager_->set_core(core_);
            audio_manager_->start_audio();
        }

        frame_count_ = 0;
        fps_         = 0.0f;

        emit({EmulatorEventType::RomLoaded});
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
            emit({EmulatorEventType::Started});
        }
    }

    void EmulatorModel::pause() {
        paused_ = true;
        if(audio_manager_) {
            audio_manager_->stop_audio();
        }
        emit({EmulatorEventType::Paused});
    }

    void EmulatorModel::resume() {
        if(isRomLoaded()) {
            paused_ = false;
            if(audio_manager_) {
                audio_manager_->start_audio();
            }
            emit({EmulatorEventType::Resumed});
        }
    }

    void EmulatorModel::stop() {
        running_ = false;
        paused_  = false;
        if(audio_manager_) {
            audio_manager_->stop_audio();
        }
        emit({EmulatorEventType::Stopped});
    }

    void EmulatorModel::reset() {
        // TODO(core): replace with IEmulatorCore::reset() once the interface exposes it
        // (plan Part 8 ask #1). Stopgap: destroy and re-instantiate the core from the
        // already-loaded ROM path.
        if(!rom_path_.has_value()) {
            return;
        }

        auto file = std::shared_ptr<Silver::File>(Silver::File::openFile(*rom_path_));
        if(!file) {
            return;
        }

        std::shared_ptr<Silver::IEmulatorCore> newCore;
        try {
            newCore = instantiateCoreForPath(*rom_path_, file);
        } catch(...) {
            return;
        }
        if(!newCore) {
            return;
        }

        core_ = std::move(newCore);

        if(audio_manager_) {
            audio_manager_->set_core(core_);
            audio_manager_->start_audio();
        }

        frame_count_ = 0;
        paused_      = false;

        emit({EmulatorEventType::Reset});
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
