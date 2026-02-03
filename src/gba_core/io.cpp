#include "gba_core/io.hpp"

#include <span>

#include "gba_core/cart.hpp"

#include "util/log.hpp"
#include "util/util.hpp"

using namespace Silver::GBA;

u32 read_u8_span(std::span<u8, 4> data) {
    u32 value = 0;
    for(size_t i = 0; i < 4; i++) {
        value |= (u32)data[i] << (i * 8);
    }

    return value;
}

IO_Bus::IO_Bus(Cartridge *cart, std::shared_ptr<Silver::File> bios_file) :
    cart(cart) {
    if(bios_file != nullptr) {
        bootrom_mode = true;
        bootrom_buffer.resize(bios_file->getSize());
        bios_file->toVector(bootrom_buffer);
    } else {
        LogError("GBA/IO") << "No BIOS file provided, skipping bootrom load." << std::endl;
    }
}

IO_Bus::~IO_Bus() { }

void IO_Bus::tick() {
    // TODO
}

u32 IO_Bus::read(u32 offset, bool bypass) {
    if(offset < 0x00003FFF) {
        if(!bootrom_mode) {
            return 0;
        }

        return read_u8_span(std::span<u8, 4>(&bootrom_buffer[offset], 4));

    } else if(bounded(offset, 0x00004000, 0x01FFFFFF)) {
        // unused
    } else if(bounded(offset, 0x02000000, 0x0203FFFF)) {
        return this->read_ram(offset);
    } else if(bounded(offset, 0x02040000, 0x02FFFFFF)) {
        // unused
    } else if(bounded(offset, 0x03000000, 0x03007FFF)) {
        return this->read_ram(offset);
    } else if(bounded(offset, 0x03008000, 0x03FFFFFF)) {
        // unused
    } else if(bounded(offset, 0x04000000, 0x040003FF)) {
        return read_reg(offset & 0x3FF);
    } else if(bounded(offset, 0x04000400, 0x04FFFFFF)) {
        // unused
    } else if(bounded(offset, 0x05000000, 0x050003FF)) {
        // BG/OBJ Palette RAM
        return 0; // TODO
    } else if(bounded(offset, 0x05000400, 0x05FFFFFF)) {
        // unused
    } else if(bounded(offset, 0x06000000, 0x06017FFF)) {
        return cart->read(offset & 0x1FFFFFF);
    } else if(bounded(offset, 0x06018000, 0x06FFFFFF)) {
        // unused
    } else if(bounded(offset, 0x07000000, 0x070003FF)) {
        return read_oam(offset & 0x3FFF);
    } else if(bounded(offset, 0x07000400, 0x07FFFFFF)) {
        // unused
    } else if(bounded(offset, 0x08000000, 0x0DFFFFFF)) {
        return cart->read(offset);
    } else if(bounded(offset, 0x0E000000, 0x0E00FFFF)) {
        return read_hram(offset & 0x7FFF);
    } else {
        LogWarn("GBA/IO") << "IO Read OOB: " << as_hex(offset) << std::endl;
    }

    return 0;
}

void IO_Bus::write(u32 offset, u32 data) {
    if(offset < 0x00003FFF) {
        LogWarn("GBA/IO") << "Attempted write to BIOS area at " << as_hex(offset) << " with data " << as_hex((u32)data);

    } else if(bounded(offset, 0x00004000, 0x01FFFFFF)) {
        // unused
    } else if(bounded(offset, 0x02000000, 0x0203FFFF)) {
        this->write_ram(offset, data);
    } else if(bounded(offset, 0x02040000, 0x02FFFFFF)) {
        // unused
    } else if(bounded(offset, 0x03000000, 0x03007FFF)) {
        this->write_ram(offset, data);
    } else if(bounded(offset, 0x03008000, 0x03FFFFFF)) {
        // unused
    } else if(bounded(offset, 0x04000000, 0x040003FE)) {
        this->write_reg(offset & 0x3FF, data);
    } else if(offset == 0x040003FF) {
    } else if(bounded(offset, 0x04000400, 0x04FFFFFF)) {
    } else if(bounded(offset, 0x05000000, 0x050003FF)) {
        // BG/OBJ Palette RAM
    } else if(bounded(offset, 0x05000400, 0x05FFFFFF)) {
        // unused
    } else if(bounded(offset, 0x06000000, 0x06017FFF)) {
        cart->write(offset & 0x1FFFFFF, data);
    } else if(bounded(offset, 0x06018000, 0x06FFFFFF)) {
        // unused
    } else if(bounded(offset, 0x07000000, 0x070003FF)) {
        this->write_oam(offset & 0x3FFF, data);
    } else if(bounded(offset, 0x07000400, 0x07FFFFFF)) {
        // unused
    } else if(bounded(offset, 0x08000000, 0x0DFFFFFF)) {
        cart->write(offset, data);
    } else if(bounded(offset, 0x0E000000, 0x0E00FFFF)) {
        this->write_hram(offset & 0x7FFF, data);
    } else {
        LogWarn("GBA/IO") << "IO Write OOB: " << as_hex(offset) << std::endl;
    }
}

u32 IO_Bus::read_reg(u32 loc) {
    LogWarn("GBA/IO") << "Unimplemented IO register read at " << as_hex((u32)loc);
    return 0;
}

void IO_Bus::write_reg(u32 loc, u32 data) {
    LogWarn("GBA/IO") << "Unimplemented IO register read at " << as_hex((u32)loc);
}

u32 IO_Bus::read_vram(u32 offset, bool bypass) {
    LogWarn("GBA/IO") << "Unimplemented VRAM read at " << as_hex((u32)offset);
    return 0;
}

void IO_Bus::write_vram(u32 offset, u32 data) {
    LogWarn("GBA/IO") << "Unimplemented VRAM write at " << as_hex((u32)offset);
}

u32 IO_Bus::read_oam(u32 offset, bool bypass) {
    LogWarn("GBA/IO") << "Unimplemented OAM read at " << as_hex((u32)offset);
    return 0;
}

void IO_Bus::write_oam(u32 offset, u32 data) {
    LogWarn("GBA/IO") << "Unimplemented OAM write at " << as_hex((u32)offset);
}

u32 IO_Bus::read_ram(u32 offset) {
    LogWarn("GBA/IO") << "Unimplemented RAM read at " << as_hex((u32)offset);
    return 0;
}

void IO_Bus::write_ram(u32 offset, u32 data) {
    LogWarn("GBA/IO") << "Unimplemented RAM write at " << as_hex((u32)offset);
}

u32 IO_Bus::read_hram(u32 offset) {
    LogWarn("GBA/IO") << "Unimplemented HRAM read at " << as_hex((u32)offset);
    return 0;
}

void IO_Bus::write_hram(u32 offset, u32 data) {
    LogWarn("GBA/IO") << "Unimplemented HRAM write at " << as_hex((u32)offset);
}

/**
 * Interface Routines
 */

/**
 * CPU Routines
 */
