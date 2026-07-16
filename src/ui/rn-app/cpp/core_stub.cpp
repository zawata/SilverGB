#include "core_stub.hpp"

namespace silvergb::stub {

CoreStub::CoreStub() {
    framebuffer_.assign(static_cast<size_t>(width_) * height_ * 4, 0);
}

bool CoreStub::loadRom(const uint8_t* data, size_t size, CartridgeMode mode) {
    if (data == nullptr || size == 0) {
        return false;
    }

    mode_ = (mode == CartridgeMode::Auto)
                ? (size > 0x8000 ? CartridgeMode::GBA : CartridgeMode::GB)
                : mode;

    if (mode_ == CartridgeMode::GBA) {
        width_ = 240;
        height_ = 160;
    } else {
        width_ = 160;
        height_ = 144;
    }
    framebuffer_.assign(static_cast<size_t>(width_) * height_ * 4, 0);
    frame_count_ = 0;
    rom_loaded_ = true;
    return true;
}

void CoreStub::setInput(uint16_t buttonMask) {
    input_ = buttonMask;
}

void CoreStub::renderTestPattern() {
    const auto phase = static_cast<uint8_t>(frame_count_ & 0xFF);
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            const size_t i = (static_cast<size_t>(y) * width_ + x) * 4;
            framebuffer_[i + 0] = static_cast<uint8_t>(x ^ phase);             // B
            framebuffer_[i + 1] = static_cast<uint8_t>(y ^ phase);             // G
            framebuffer_[i + 2] = static_cast<uint8_t>((x + y) ^ phase);       // R
            framebuffer_[i + 3] = 0xFF;                                        // A
        }
    }
}

const std::vector<uint8_t>& CoreStub::runFrame() {
    if (rom_loaded_) {
        renderTestPattern();
    }
    ++frame_count_;
    return framebuffer_;
}

const char* CoreStub::version() {
    return "silvergb-stub 0.1.0";
}

} // namespace silvergb::stub
