#pragma once

#include "util/audio_engine.hpp"
#include "util/types/pixel.hpp"

struct breakpoint_exception: public std::exception {
    breakpoint_exception() = default;
};

namespace Silver {
    struct IORegisterEntry {
        std::string name;
        uint32_t    addr;
        uint32_t    value;
        uint8_t     width; // 1, 2, 4
    };

    struct RegisterEntry {
        std::string name;
        uint32_t    value;
        uint8_t     width;
    };

    struct DisassemblyResult {
        std::string text;
        uint8_t     size; // 1, 2, 4
    };

    struct JoypadState {
        bool a, b;
        bool start, select;
        bool up, down, left, right;
        bool r, l;
    };

    class IEmulatorCore {
    public:
        [[nodiscard]] virtual u32 getNativeWidth() const  = 0;
        [[nodiscard]] virtual u32 getNativeHeight() const = 0;

        explicit IEmulatorCore(std::shared_ptr<Audio::AudioBufferManager<float>> audio_manager) :
            audio_buffer_manager(std::move(audio_manager)) { }

        virtual ~IEmulatorCore()                                                                    = default;

        // Tick Functions

        virtual void tick_once()                                                                    = 0;
        virtual void tick_instr()                                                                   = 0;
        virtual void tick_frame()                                                                   = 0;
        virtual void tick_delta_or_frame()                                                          = 0;
        //    void tick_audio_buffer(u8* buf, int buf_len);

        virtual bool is_frame_ready()                                                               = 0;

        // Emulator Functions

        virtual void set_input_state(JoypadState const &state)                                      = 0;
        virtual void do_audio_callback(std::vector<Audio::Frame<float>> &buf, size_t frame_count)   = 0;
        virtual const std::vector<Silver::Pixel> &getPixelBuffer()                                  = 0;

        // Debug Functions

        virtual uint8_t                           readByteRaw(uint32_t addr)                        = 0;
        virtual DisassemblyResult                 disassemble(uint32_t addr)                        = 0;
        virtual void                              getIORegisters(std::vector<IORegisterEntry> &out) = 0;
        virtual void                              getCPURegisters(std::vector<RegisterEntry> &out)  = 0;
        virtual std::vector<std::string>          getAvailableMaps()                                = 0;
        virtual void                              getMapData(const std::string &mapName, std::vector<uint8_t> &out) = 0;

        virtual void                              set_bp(u16 bp, bool en)                                           = 0;
        virtual u16                               get_bp()                                                          = 0;
        virtual void                              set_bp_active(bool en)                                            = 0;
        virtual bool                              get_bp_active()                                                   = 0;

    protected:
        std::shared_ptr<Audio::AudioBufferManager<float>> audio_buffer_manager;
    };

} // namespace Silver
