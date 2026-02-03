#pragma once

#include <vector>

#include "gba_core/cart.hpp"

namespace Silver::GBA {

    class IO_Bus {
    public:
        explicit IO_Bus(Cartridge *cart, std::shared_ptr<Silver::File> bios = nullptr);

        ~IO_Bus();

        void tick();

        u32  read(u32 offset, bool bypass = false);
        void write(u32 offset, u32 data);

        u32  read_reg(u32 loc);
        void write_reg(u32 loc, u32 data);

        u32  read_vram(u32 loc, bool bypass = false);
        void write_vram(u32 loc, u32 data);

        u32  read_oam(u32 loc, bool bypass = false);
        void write_oam(u32 loc, u32 data);

        u32  read_ram(u32 loc);
        void write_ram(u32 loc, u32 data);

        u32  read_hram(u32 loc);
        void write_hram(u32 loc, u32 data);

    private:
        Cartridge      *cart;
        std::vector<u8> bootrom_buffer;

        bool            gbc_mode;
        bool            bootrom_mode = false;
    };

} // namespace Silver::GBA