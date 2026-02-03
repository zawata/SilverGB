#pragma once

#include <optional>

#include "util/audio_engine.hpp"
#include "util/file.hpp"
#include "util/types/pixel.hpp"

#include "../common/core.hpp"
#include "cpu.hpp"
#include "defs.hpp"
#include "io.hpp"

namespace Silver::GBA {
    class Core: public IEmulatorCore {
    public:
        static constexpr u32 native_width  = 240;
        static constexpr u32 native_height = 160;

        explicit Core(
                const std::shared_ptr<Silver::File>                &rom,
                const std::optional<std::shared_ptr<Silver::File>> &bootrom = std::nullopt);
        ~Core();

        [[nodiscard]] u32 getNativeWidth() const override;
        [[nodiscard]] u32 getNativeHeight() const override;

        void              tick_once() override;
        void              tick_instr() override;
        void              tick_frame() override;
        void              tick_delta_or_frame() override;

        bool              is_frame_ready() override;

        void              set_input_state(Silver::JoypadState const &state) override;
        void              do_audio_callback(std::vector<Audio::Frame<float>> &buf, size_t frame_count) override;
        const std::vector<Silver::Pixel> &getPixelBuffer() override;

        u8                                readByteRaw(uint32_t addr) override;
        Silver::DisassemblyResult         disassemble(uint32_t addr) override;
        void                              getIORegisters(std::vector<IORegisterEntry> &out) override;
        void                              getCPURegisters(std::vector<RegisterEntry> &out) override;
        std::vector<std::string>          getAvailableMaps() override;
        void                              getMapData(const std::string &mapName, std::vector<u8> &out) override;

        std::pair<u8, u8>                 getTileLineByAddr(u16 addr, bool bank1);
        void               parseTileLine(std::array<Silver::Pixel, 8> &arr, u8 byte_1, u8 byte_2, u8 bg_attr);
        std::pair<u16, u8> calcTileAddrForCoordinate(bool window, u8 x, u8 y);

        std::vector<u8>    getOAMEntry(int index);
        void               getVRAMBuffer(std::vector<Pixel> &vec, u8 vramIdx, bool vramBank);
        void               getBGBuffer(std::vector<Pixel> &vec);
        // void getWNDBuffer(u8 *buf);

        void               set_bp(u16 bp, bool en) override;
        u16                get_bp() override;
        void               set_bp_active(bool en) override;
        bool               get_bp_active() override;

    private:
        std::vector<RegisterEntry> cpu_register_entries = {
            {  "R0", 0, 4},
            {  "R1", 0, 4},
            {  "R2", 0, 4},
            {  "R3", 0, 4},
            {  "R4", 0, 4},
            {  "R5", 0, 4},
            {  "R6", 0, 4},
            {  "R7", 0, 4},
            {  "R8", 0, 4},
            {  "R9", 0, 4},
            { "R10", 0, 4},
            { "R11", 0, 4},
            { "R12", 0, 4},
            {  "SP", 0, 4},
            {  "LR", 0, 4},
            {  "PC", 0, 4},
            {"CPSR", 0, 4},
        };

        std::vector<IORegisterEntry> io_register_entries = {
            {    "DISPCNT",     DISPCNT, 0, 2},
            {       "UND0",        UND0, 0, 2},
            {   "DISPSTAT",    DISPSTAT, 0, 2},
            {     "VCOUNT",      VCOUNT, 0, 2},
            {     "BG0CNT",      BG0CNT, 0, 2},
            {     "BG1CNT",      BG1CNT, 0, 2},
            {     "BG2CNT",      BG2CNT, 0, 2},
            {     "BG3CNT",      BG3CNT, 0, 2},
            {    "BG0HOFS",     BG0HOFS, 0, 2},
            {    "BG0VOFS",     BG0VOFS, 0, 2},
            {    "BG1HOFS",     BG1HOFS, 0, 2},
            {    "BG1VOFS",     BG1VOFS, 0, 2},
            {    "BG2HOFS",     BG2HOFS, 0, 2},
            {    "BG2VOFS",     BG2VOFS, 0, 2},
            {    "BG3HOFS",     BG3HOFS, 0, 2},
            {    "BG3VOFS",     BG3VOFS, 0, 2},
            {      "BG2PA",       BG2PA, 0, 2},
            {      "BG2PB",       BG2PB, 0, 2},
            {      "BG2PC",       BG2PC, 0, 2},
            {      "BG2PD",       BG2PD, 0, 2},
            {       "BG2X",        BG2X, 0, 4},
            {       "BG2Y",        BG2Y, 0, 4},
            {      "BG3PA",       BG3PA, 0, 2},
            {      "BG3PB",       BG3PB, 0, 2},
            {      "BG3PC",       BG3PC, 0, 2},
            {      "BG3PD",       BG3PD, 0, 2},
            {       "BG3X",        BG3X, 0, 4},
            {       "BG3Y",        BG3Y, 0, 4},
            {      "WIN0H",       WIN0H, 0, 2},
            {      "WIN1H",       WIN1H, 0, 2},
            {      "WIN0V",       WIN0V, 0, 2},
            {      "WIN1V",       WIN1V, 0, 2},
            {      "WININ",       WININ, 0, 2},
            {     "WINOUT",      WINOUT, 0, 2},
            {     "MOSAIC",      MOSAIC, 0, 2},
            {     "BLDCNT",      BLDCNT, 0, 2},
            {   "BLDALPHA",    BLDALPHA, 0, 2},
            {       "BLDY",        BLDY, 0, 2},
            {"SOUND1CNT_L", SOUND1CNT_L, 0, 2},
            {"SOUND1CNT_H", SOUND1CNT_H, 0, 2},
            {"SOUND1CNT_X", SOUND1CNT_X, 0, 2},
            {"SOUND2CNT_L", SOUND2CNT_L, 0, 2},
            {"SOUND2CNT_H", SOUND2CNT_H, 0, 2},
            {"SOUND3CNT_L", SOUND3CNT_L, 0, 2},
            {"SOUND3CNT_H", SOUND3CNT_H, 0, 2},
            {"SOUND3CNT_X", SOUND3CNT_X, 0, 2},
            {"SOUND4CNT_L", SOUND4CNT_L, 0, 2},
            {"SOUND4CNT_H", SOUND4CNT_H, 0, 2},
            { "SOUNDCNT_L",  SOUNDCNT_L, 0, 2},
            { "SOUNDCNT_H",  SOUNDCNT_H, 0, 2},
            { "SOUNDCNT_X",  SOUNDCNT_X, 0, 2},
            {  "SOUNDBIAS",   SOUNDBIAS, 0, 2},
            {     "FIFO_A",      FIFO_A, 0, 4},
            {     "FIFO_B",      FIFO_B, 0, 4},
            {    "DMA0SAD",     DMA0SAD, 0, 4},
            {    "DMA0DAD",     DMA0DAD, 0, 4},
            {  "DMA0CNT_L",   DMA0CNT_L, 0, 2},
            {  "DMA0CNT_H",   DMA0CNT_H, 0, 2},
            {    "DMA1SAD",     DMA1SAD, 0, 4},
            {    "DMA1DAD",     DMA1DAD, 0, 4},
            {  "DMA1CNT_L",   DMA1CNT_L, 0, 2},
            {  "DMA1CNT_H",   DMA1CNT_H, 0, 2},
            {    "DMA2SAD",     DMA2SAD, 0, 4},
            {    "DMA2DAD",     DMA2DAD, 0, 4},
            {  "DMA2CNT_L",   DMA2CNT_L, 0, 2},
            {  "DMA2CNT_H",   DMA2CNT_H, 0, 2},
            {    "DMA3SAD",     DMA3SAD, 0, 4},
            {    "DMA3DAD",     DMA3DAD, 0, 4},
            {  "DMA3CNT_L",   DMA3CNT_L, 0, 2},
            {  "DMA3CNT_H",   DMA3CNT_H, 0, 2},
            {   "TM0CNT_L",    TM0CNT_L, 0, 2},
            {   "TM0CNT_H",    TM0CNT_H, 0, 2},
            {   "TM1CNT_L",    TM1CNT_L, 0, 2},
            {   "TM1CNT_H",    TM1CNT_H, 0, 2},
            {   "TM2CNT_L",    TM2CNT_L, 0, 2},
            {   "TM2CNT_H",    TM2CNT_H, 0, 2},
            {   "TM3CNT_L",    TM3CNT_L, 0, 2},
            {   "TM3CNT_H",    TM3CNT_H, 0, 2},
            {  "SIODATA32",   SIODATA32, 0, 4},
            {  "SIOMULTI0",   SIOMULTI0, 0, 2},
            {  "SIOMULTI1",   SIOMULTI1, 0, 2},
            {  "SIOMULTI2",   SIOMULTI2, 0, 2},
            {  "SIOMULTI3",   SIOMULTI3, 0, 2},
            {     "SIOCNT",      SIOCNT, 0, 2},
            {"SIOMLT_SEND", SIOMLT_SEND, 0, 2},
            {   "SIODATA8",    SIODATA8, 0, 2},
            {   "KEYINPUT",    KEYINPUT, 0, 2},
            {     "KEYCNT",      KEYCNT, 0, 2},
            {       "RCNT",        RCNT, 0, 2},
            {     "JOYCNT",      JOYCNT, 0, 2},
            {   "JOY_RECV",    JOY_RECV, 0, 4},
            {  "JOY_TRANS",   JOY_TRANS, 0, 4},
            {    "JOYSTAT",     JOYSTAT, 0, 2},
            {         "IE",          IE, 0, 2},
            {         "IF",          IF, 0, 2},
            {    "WAITCNT",     WAITCNT, 0, 2},
            {        "IME",         IME, 0, 2},
            {    "POSTFLG",     POSTFLG, 0, 1},
            {    "HALTCNT",     HALTCNT, 0, 1},
            {       "UND2",        UND2, 0, 4},
        };

        // Memory     *mem;
        Cartridge *cart;
        // APU        *apu;
        // PPU        *ppu;
        // Joypad     *joy;
        IO_Bus    *io;
        CPU       *cpu;

        // gb_device_t device;

        bool       frame_ready = false;

        u16        breakpoint  = 0;
        bool       bp_active   = false;
    };

} // namespace Silver