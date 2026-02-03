#pragma once

#include "util/audio_engine.hpp"
#include "util/file.hpp"
#include "util/types/pixel.hpp"

#include "../common/core.hpp"
#include "cpu.hpp"
#include "defs.hpp"
#include "io.hpp"
#include "ppu.hpp"

namespace Silver::GB {
    class Core: public IEmulatorCore {
    public:
        static constexpr u32 native_width       = PPU::native_width;
        static constexpr u32 native_height      = PPU::native_height;
        static constexpr u32 native_pixel_count = PPU::native_pixel_count;

        explicit Core(
                const std::shared_ptr<Silver::File>                &rom,
                const std::optional<std::shared_ptr<Silver::File>> &bootrom = std::nullopt,
                gb_device_t                                         device  = device_GBC);
        ~Core();

        u32  getNativeWidth() const override;
        u32  getNativeHeight() const override;

        void tick_once() override;
        void tick_instr() override;
        void tick_frame() override;
        void tick_delta_or_frame() override;

        bool is_frame_ready() override;

        void set_input_state(Silver::JoypadState const &state) override;
        void do_audio_callback(std::vector<Audio::Frame<float>> &buf, size_t frame_count) override;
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

        void               set_bp(u16 bp, bool en = false) override;
        u16                get_bp() override;
        void               set_bp_active(bool en) override;
        bool               get_bp_active() override;

    private:
        std::vector<RegisterEntry> cpu_register_entries = {
            {"AF", 0, 16},
            {"BC", 0, 16},
            {"DE", 0, 16},
            {"HL", 0, 16},
            {"SP", 0, 16},
            {"PC", 0, 16},
        };

        std::vector<IORegisterEntry> io_register_entries = {
            {   "P1",    P1_REG, 0, 1},
            {   "SB",    SB_REG, 0, 1},
            {   "SC",    SC_REG, 0, 1},
            {  "DIV",   DIV_REG, 0, 1},
            { "TIMA",  TIMA_REG, 0, 1},
            {  "TMA",   TMA_REG, 0, 1},
            {  "TAC",   TAC_REG, 0, 1},
            {   "IF",    IF_REG, 0, 1},
            { "NR10",  NR10_REG, 0, 1},
            { "NR11",  NR11_REG, 0, 1},
            { "NR12",  NR12_REG, 0, 1},
            { "NR13",  NR13_REG, 0, 1},
            { "NR14",  NR14_REG, 0, 1},
            { "NR20",  NR20_REG, 0, 1},
            { "NR21",  NR21_REG, 0, 1},
            { "NR22",  NR22_REG, 0, 1},
            { "NR23",  NR23_REG, 0, 1},
            { "NR24",  NR24_REG, 0, 1},
            { "NR30",  NR30_REG, 0, 1},
            { "NR31",  NR31_REG, 0, 1},
            { "NR32",  NR32_REG, 0, 1},
            { "NR33",  NR33_REG, 0, 1},
            { "NR34",  NR34_REG, 0, 1},
            { "NR40",  NR40_REG, 0, 1},
            { "NR41",  NR41_REG, 0, 1},
            { "NR42",  NR42_REG, 0, 1},
            { "NR43",  NR43_REG, 0, 1},
            { "NR44",  NR44_REG, 0, 1},
            { "NR50",  NR50_REG, 0, 1},
            { "NR51",  NR51_REG, 0, 1},
            { "NR52",  NR52_REG, 0, 1},
            { "LCDC",  LCDC_REG, 0, 1},
            { "STAT",  STAT_REG, 0, 1},
            {  "SCY",   SCY_REG, 0, 1},
            {  "SCX",   SCX_REG, 0, 1},
            {   "LY",    LY_REG, 0, 1},
            {  "LYC",   LYC_REG, 0, 1},
            {  "DMA",   DMA_REG, 0, 1},
            {  "BGP",   BGP_REG, 0, 1},
            { "OBP0",  OBP0_REG, 0, 1},
            { "OBP1",  OBP1_REG, 0, 1},
            {   "WY",    WY_REG, 0, 1},
            {   "WX",    WX_REG, 0, 1},
            { "KEY0",  KEY0_REG, 0, 1},
            { "KEY1",  KEY1_REG, 0, 1},
            {  "VBK",   VBK_REG, 0, 1},
            {"ROMEN", ROMEN_REG, 0, 1},
            {"HDMA1", HDMA1_REG, 0, 1},
            {"HDMA2", HDMA2_REG, 0, 1},
            {"HDMA3", HDMA3_REG, 0, 1},
            {"HDMA4", HDMA4_REG, 0, 1},
            {"HDMA5", HDMA5_REG, 0, 1},
            {   "RP",    RP_REG, 0, 1},
            { "BCPS",  BCPS_REG, 0, 1},
            { "BCPD",  BCPD_REG, 0, 1},
            { "OCPS",  OCPS_REG, 0, 1},
            { "OCPD",  OCPD_REG, 0, 1},
            { "OPRI",  OPRI_REG, 0, 1},
            { "SVBK",  SVBK_REG, 0, 1},
            {   "IE",    IE_REG, 0, 1},
        };

        Memory     *mem;
        Cartridge  *cart;
        APU        *apu;
        PPU        *ppu;
        Joypad     *joy;
        IO_Bus     *io;
        CPU        *cpu;

        gb_device_t device;

        bool        frame_ready = false;

        u16         breakpoint  = 0;
        bool        bp_active   = false;
    };

} // namespace Silver