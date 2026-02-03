#include "core.hpp"

#include <array>
#include <chrono>
#include <vector>

#include "util/audio_engine.hpp"
#include "util/bit.hpp"
#include "util/log.hpp"
#include "util/types/pixel.hpp"

#include "defs.hpp"

using namespace jnk0le;
using namespace Silver::GBA;

Core::Core(const std::shared_ptr<Silver::File> &rom, const std::optional<std::shared_ptr<Silver::File>> &bootrom) :
    IEmulatorCore(std::make_shared<Audio::AudioBufferManager<float>>(2048)) {
    LogInfo("GBA/Core") << "Starting Core";

    cart = new Cartridge(rom);
    io   = new IO_Bus(cart, bootrom.has_value() ? bootrom.value() : nullptr);
    cpu  = new CPU(io, bootrom.has_value());
}

Core::~Core() {
    delete cpu;
    delete io;
    delete cart;
}

u32  Core::getNativeWidth() const { return native_width; }
u32  Core::getNativeHeight() const { return native_height; }

/**
 * Tick Functions
 */
void Core::tick_once() { cpu->tick(); }

void Core::tick_instr() {
    // GBA instructions are usually 1 tick or more, but for now just one tick
    tick_once();

    // if(cpu->getRegisters().PC == breakpoint && bp_active) {
    //     bp_active = false;
    //     throw breakpoint_exception();
    // }
}

void Core::tick_frame() {
    // TODO: Implement GBA frame tick
}

void Core::tick_delta_or_frame() {
    // TODO: Implement GBA delta/frame tick
}

bool Core::is_frame_ready() { return this->frame_ready; }

/**
 * Interface Functions
 */
void Core::set_input_state(Silver::JoypadState const &state) {
    // TODO: Implement GBA input state
}

void Core::do_audio_callback(std::vector<Audio::Frame<float>> &buf, size_t frame_count) {
    if(audio_buffer_manager->getBufferSize() != frame_count) {
        LogWarn("Core") << "Updating Audio Buffer Size " << audio_buffer_manager->getBufferSize() << " -> "
                        << frame_count;
        audio_buffer_manager->setBufferSize(frame_count);

        return;
    }

    audio_buffer_manager->read(buf);
}

const std::vector<Silver::Pixel> &Core::getPixelBuffer() {
    static std::vector<Silver::Pixel> empty;
    return empty;
}

/**
 * Debug Functions
 */

u8                        Core::readByteRaw(uint32_t addr) { return io->read(addr, true); }

Silver::DisassemblyResult Core::disassemble(uint32_t addr) {
    // TODO: implement GBA disassembly
    return {"GBA DISASM NOT IMPL", 4};
}

void Core::getIORegisters(std::vector<IORegisterEntry> &out) {
    for(auto &entry : io_register_entries) {
        entry.value = io->read_reg(entry.addr);
        out.push_back(entry);
    }
}

void Core::getCPURegisters(std::vector<RegisterEntry> &out) {
    // TODO: implement GBA register fetch
    out = cpu_register_entries;
}

std::vector<std::string> Core::getAvailableMaps() { return {"VRAM", "OAM", "Palette"}; }

void                     Core::getMapData(const std::string &mapName, std::vector<u8> &out) { }

/**
 * Breakpoint Functions
 */
void                     Core::set_bp(u16 bp, bool en) {
    breakpoint = bp;
    set_bp_active(en);
}

u16  Core::get_bp() { return breakpoint; }

void Core::set_bp_active(bool en) { bp_active = en; }
bool Core::get_bp_active() { return bp_active; }
