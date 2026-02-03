#include "core.hpp"

#include <array>
#include <chrono>
#include <vector>

#include "util/audio_engine.hpp"
#include "util/bit.hpp"
#include "util/log.hpp"
#include "util/types/pixel.hpp"

#include "defs.hpp"
#include "joy.hpp"
#include "ppu.hpp"

using namespace jnk0le;

using namespace Silver::GB;

Core::Core(
        const std::shared_ptr<Silver::File> &rom, const std::optional<std::shared_ptr<Silver::File>> &bootrom,
        gb_device_t device) :
    IEmulatorCore(std::make_shared<Audio::AudioBufferManager<float>>(2048)), device(device) {
    LogInfo("GB/Core") << "Starting Core with CPU: " << cpu_names[device];

    // Class Usage Heirarchy in diagram form
    // +-----+    +-----+      +------+
    // | CPU | -> | IO_ | -+-> | CART |
    // +-----+    +-----+  |   +------+
    //    |          |     |
    //    |          |     |   +-----+
    //    |          |     +-> | PPU | --+
    //    |          |     |   +-----+   |
    //    |          |     |             |
    //    |          |     |   +-----+   |
    //    |          |     +-> | APU | --+
    //    |          |     |   +-----+   |
    //    |          |     |             |
    //    |          |     |   +-----+   |
    //    |          |     +-> | JOY | --+
    //    |          |         +-----+   |
    //    |          |                   |
    //    |          |                   |   +-----+
    //    +----------+-------------------+-> | MEM |
    //                                       +-----+

    // TOOD: switch to smart pointers
    cart = new Cartridge(rom);
    mem  = new Memory(device, bootrom.has_value());

    apu  = new APU(bootrom.has_value());
    ppu  = new PPU(cart, mem, device, bootrom.has_value());
    joy  = new Joypad(mem);

    io   = new IO_Bus(mem, apu, ppu, joy, cart, device, bootrom);
    cpu  = new CPU(mem, io, device, bootrom.has_value());
}

Core::~Core() {
    delete cpu;
    delete io;
    delete joy;
    delete ppu;
    delete apu;
    delete mem;
    delete cart;
}

u32  Core::getNativeWidth() const { return native_width; }
u32  Core::getNativeHeight() const { return native_height; }

/**
 * Tick Functions
 */
void Core::tick_once() {
    // can't check breakpoints on single tick functions
    cpu->tick();
    apu->tick();
    this->frame_ready = ppu->tick();
}

void Core::tick_instr() {
    for(int i = 0; i < 4; i++) {
        tick_once();
    }

    if(cpu->getRegisters().PC == breakpoint && bp_active) {
        bp_active = false;
        throw breakpoint_exception();
    }
}

void Core::tick_frame() {

    u32   tick_cntr        = 0;
    float audio_tick_accum = 0.0f;
    bool  instr_completed;

    do {
        instr_completed = cpu->tick();
        apu->tick();
        this->frame_ready = ppu->tick();

        if(bp_active && instr_completed && cpu->getRegisters().PC == breakpoint) {
            bp_active = false;
            throw breakpoint_exception();
        }

        if(tick_cntr++ >= audio_tick_accum) {
            float left, right;
            apu->sample(&left, &right);
            audio_buffer_manager->writeOne({left, right});

            audio_tick_accum += 87.381f; // 4194304 MHz / 48000 Hz
        }
    } while(!this->frame_ready);
}

// TODO: check this implementation later
void Core::tick_delta_or_frame() {
    using Clock = std::chrono::high_resolution_clock;
    static Clock::time_point last_invocation;

    u64                      nsDelta = (Clock::now() - last_invocation).count();
    u64                      totalTicks;

    if(dev_is_SGB(this->device)) {
        // 4.194304 MHz = 238.42 ns(p);
        totalTicks = nsDelta * 238.42f;
    } else if(dev_is_GBC(this->device)) {
        // 8.388688 MHz = 119.21 ns(p);
        totalTicks = nsDelta * 119.21f;
    } else {
        // 4.295454 MHz = 232.80 ns(p);
        totalTicks = nsDelta * 232.8f;
    }

    for(u64 i; i < totalTicks || !this->frame_ready; i++) {
        this->tick_once();
    }

    last_invocation = Clock::now();
}

bool Core::is_frame_ready() { return this->frame_ready; }

/**
 * Interface Functions
 */
void Core::set_input_state(Silver::JoypadState const &state) {
    Joypad::button_states_t btn_states;
    btn_states.a      = state.a;
    btn_states.b      = state.b;
    btn_states.start  = state.start;
    btn_states.select = state.select;
    btn_states.up     = state.up;
    btn_states.down   = state.down;
    btn_states.left   = state.left;
    btn_states.right  = state.right;

    joy->set_input_state(btn_states);
}

void Core::do_audio_callback(std::vector<Audio::Frame<float>> &buf, size_t frame_count) {
    if(audio_buffer_manager->getBufferSize() != frame_count) {
        LogWarn("Core") << "Updating Audio Buffer Size " << audio_buffer_manager->getBufferSize() << " -> "
                        << frame_count;
        audio_buffer_manager->setBufferSize(frame_count);

        // updating the buffer size reinitializes the internal buffers, so we can't return audio this call
        return;
    }

    audio_buffer_manager->read(buf);
}

const std::vector<Silver::Pixel> &Core::getPixelBuffer() { return this->ppu->getPixelBuffer(); }

/**
 * Debug Functions
 */

u8                                Core::readByteRaw(uint32_t addr) {
    DebugCheck(addr <= 0xFFFF) << "Core::readByteRaw: Address out of bounds: " << as_hex(addr);

    return io->read(addr & 0xFFFF, true);
}

Silver::DisassemblyResult Core::disassemble(uint32_t addr) {
    DebugCheck(addr <= 0xFFFF) << "Core::disassemble: Address out of bounds: " << as_hex(addr);

    return cpu->disassemble(addr);
}

void Core::getIORegisters(std::vector<IORegisterEntry> &out) {
    for(auto &entry : io_register_entries) {
        entry.value = io->read_reg(static_cast<u8>(entry.addr));
        out.push_back(entry);
    }
}

void Core::getCPURegisters(std::vector<RegisterEntry> &out) {
    auto regs                     = cpu->getRegisters();
    cpu_register_entries[0].value = regs.AF;
    cpu_register_entries[1].value = regs.BC;
    cpu_register_entries[2].value = regs.DE;
    cpu_register_entries[3].value = regs.HL;
    cpu_register_entries[4].value = regs.SP;
    cpu_register_entries[5].value = regs.PC;
    out                           = cpu_register_entries;
}

std::vector<std::string> Core::getAvailableMaps() { return {"VRAM Bank 0", "VRAM Bank 1", "BG Map", "OAM"}; }

void                     Core::getMapData(const std::string &mapName, std::vector<u8> &out) {
    if(mapName == "VRAM Bank 0") {
        for(u16 i = 0x8000; i < 0xA000; i++) {
            out.push_back(mem->read_vram(i, true, false));
        }
    } else if(mapName == "VRAM Bank 1") {
        for(u16 i = 0x8000; i < 0xA000; i++) {
            out.push_back(mem->read_vram(i, true, true));
        }
    } else if(mapName == "BG Map") {
        u16 base = Bit::test(mem->registers.LCDC, 3) ? 0x9C00 : 0x9800;
        for(u16 i = base; i < base + 2048; i++) {
            out.push_back(mem->read_vram(i, true, false));
        }
    } else if(mapName == "OAM") {
        for(u16 i = 0; i < 160; i++) {
            out.push_back(mem->read_oam(i, true));
        }
    }
}

/**
 * Util Functions
 */
void write_5bit_color(u8 *loc, u16 color) {
    *loc++ = (((color >> 0) & 0x001F) * 527 + 23) >> 6;
    *loc++ = (((color >> 5) & 0x001F) * 527 + 23) >> 6;
    *loc++ = (((color >> 10) & 0x001F) * 527 + 23) >> 6;
}

std::vector<u8> Core::getOAMEntry(int index) {
    if(index >= 40) {
        return {};
    }

    PPU::obj_sprite_t sprite    = ppu->oam_fetch_sprite(index);

    u16               base_addr = 0x8000 & ((u16)(sprite.tile_num)) << 5;

    std::vector<u8>   ret_vec;
    u8                palette = mem->read_reg(Bit::test(sprite.attrs, 4) ? OBP1_REG : OBP0_REG);
    for(int i = 0; i < 16; i += 2) {
        u8 b1 = mem->read_oam(base_addr | i), b2 = mem->read_oam(base_addr | i + 1);

        for(int j = 0; j < 8; j++) {
            u8 out_color = ((b1 >> (7 - j)) & 1);
            out_color |= ((b2 >> (7 - j)) & 1) << 1;

            u8 colors[3] = {0};
            write_5bit_color(colors, PPU::gb_palette.colors[(palette >> (out_color * 2)) & 0x3]);
            ret_vec.push_back(colors[0]);
            ret_vec.push_back(colors[1]);
            ret_vec.push_back(colors[2]);
        }
    }

    return ret_vec;
}

/**
 * Breakpoint Functions
 */
void Core::set_bp(u16 bp, bool en) {
    breakpoint = bp;
    set_bp_active(en);
}

u16  Core::get_bp() { return breakpoint; }

void Core::set_bp_active(bool en) { bp_active = en; }
bool Core::get_bp_active() { return bp_active; }

#define Y_FLIP_BIT         6
#define X_FLIP_BIT         5
#define GBC_VRAM_BANK_BIT  3
#define GBC_PALETTE_MASK   0x7

#define BG_PRIORITY(attr)  (Bit::test((attr), PRIORITY_BIT))
#define BG_Y_FLIP(attr)    (Bit::test((attr), Y_FLIP_BIT))
#define BG_X_FLIP(attr)    (Bit::test((attr), X_FLIP_BIT))
#define BG_VRAM_BANK(attr) (Bit::test((attr), GBC_VRAM_BANK_BIT)) // false if bank 0
#define BG_PALETTE(attr)   ((attr) & GBC_PALETTE_MASK)
#define reg(X)             (mem->registers.X)

std::pair<u16, u8> Core::calcTileAddrForCoordinate(bool window, u8 x_tile, u8 y) {
    u8   y_tile   = y >> 3;

    bool map_bit  = window ? Bit::test(reg(LCDC), 6) : Bit::test(reg(LCDC), 3);

    u16  base     = Bit::test(reg(LCDC), 3) ? 0x9C00 : 0x9800;
    u16  loc      = base + x_tile + (y_tile * 32);
    u8   tile_idx = mem->read_vram(loc, true, false);
    u8   bg_attr;

    if(dev_is_GBC(device) && !mem->get_dmg_compat_mode()) {
        bg_attr = mem->read_vram(loc, true, true);
    }

    u16 tile_addr = 0x8000;
    if(Bit::test(tile_idx, 7)) {
        tile_addr += 0x0800;
    } else if(!Bit::test(reg(LCDC), 4)) {
        tile_addr += 0x1000;
    }

    u8 tile_y_line = y & 0x7;
    if(dev_is_GBC(device) && !mem->get_dmg_compat_mode() && BG_Y_FLIP(bg_attr)) {
        tile_y_line = 7 - tile_y_line;
    }

    tile_addr += ((tile_idx & 0x7F) << 4) | (tile_y_line << 1);
    return {tile_addr, bg_attr};
}

std::pair<u8, u8> Core::getTileLineByAddr(u16 addr, bool bank1) {
    return {mem->read_vram(addr, true, bank1), mem->read_vram(addr + 1, true, bank1)};
}

// 16x8 tiles, 128x64 pixels
void Core::getVRAMBuffer(std::vector<Pixel> &vec, u8 vramIdx, bool vramBank) {
    u16 baseAddr = 0x8000;

    if(vramIdx == 1) {
        baseAddr += 0x800;
    } else if(vramIdx == 2) {
        baseAddr += 0x1000;
    }

    for(u8 y = 0; y < 64; y++) {
        for(u8 x_tile = 0; x_tile < 16; x_tile++) {
            u8  y_tile      = y >> 3;
            u8  tile_idx    = (y_tile << 4) + x_tile;
            u8  tile_y_line = y & 0x7;
            u16 addr        = baseAddr;
            addr += ((tile_idx & 0x7F) << 4) | (tile_y_line << 1);

            u8 byte_1, byte_2;
            std::tie(byte_1, byte_2)             = getTileLineByAddr(addr, vramBank);

            std::array<PPU::fifo_color_t, 8> arr = {0};
            ppu->process_tile_line(arr, byte_1, byte_2, 0);
            for(const auto &color : arr) {
                auto pixel = Silver::Pixel::makeFromRGB15(color.palette->colors[color.color_idx]);
                vec.push_back(pixel);
            }
        }
    }
}

// 32 x 32 tiles, 256x256 pixels
void Core::getBGBuffer(std::vector<Pixel> &vec) {
    for(int y = 0; y < 256; y++) {
        for(int x_tile = 0; x_tile < 32; x_tile++) {
            u16 tile_addr;
            u8  bg_attr;
            std::tie(tile_addr, bg_attr) = calcTileAddrForCoordinate(false, x_tile, y);

            u8 byte_1, byte_2;
            std::tie(byte_1, byte_2)             = getTileLineByAddr(tile_addr, BG_VRAM_BANK(bg_attr));

            std::array<PPU::fifo_color_t, 8> arr = {0};
            ppu->process_tile_line(arr, byte_1, byte_2, bg_attr);
            for(const auto &color : arr) {
                auto pixel = Silver::Pixel::makeFromRGB15(color.palette->colors[color.color_idx]);
                vec.push_back(pixel);
            }
        }
    }
}

// void Core::getWNDBuffer(std::vector<Pixel> &vec) {
//     for(int y = 0; y < 256; y++) {
//         for(int x_tile = 0; x_tile < 32; x_tile++) {
//             u16 tile_addr;
//             u8  bg_attr;
//             std::tie(tile_addr, bg_attr) = calcTileAddrForCoordinate(false, x_tile, y);
//
//             u8 byte_1, byte_2;
//             std::tie(byte_1, byte_2)             = getTileLineByAddr(tile_addr, BG_VRAM_BANK(bg_attr));
//
//             std::array<PPU::fifo_color_t, 8> arr = {0};
//             ppu->process_tile_line(arr, byte_1, byte_2, bg_attr);
//             for(const auto &color : arr) {
//                 auto pixel = Silver::Pixel::makeFromRGB15(color.palette->colors[color.color_idx]);
//                 vec.push_back(pixel);
//             }
//         }
//     }
// }

#undef reg
