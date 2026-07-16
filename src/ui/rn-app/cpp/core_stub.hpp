#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace silvergb::stub {

enum class CartridgeMode : int { Auto = 0, GB = 1, GBA = 2 };

class CoreStub {
public:
    CoreStub();

    bool loadRom(const uint8_t* data, size_t size, CartridgeMode mode);
    void setInput(uint16_t buttonMask);

    // Returns BGRA8888. Size = width()*height()*4 bytes.
    const std::vector<uint8_t>& runFrame();

    [[nodiscard]] int width() const { return width_; }
    [[nodiscard]] int height() const { return height_; }

    [[nodiscard]] static const char* version();

private:
    void renderTestPattern();

    CartridgeMode mode_{CartridgeMode::GB};
    int width_{160};
    int height_{144};
    uint16_t input_{0};
    uint64_t frame_count_{0};
    bool rom_loaded_{false};
    std::vector<uint8_t> framebuffer_;
};

} // namespace silvergb::stub
