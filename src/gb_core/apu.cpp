#include "apu.hpp"

#include "util/bit.hpp"
#include "util/log.hpp"
#include "util/util.hpp"

#include "defs.hpp"

using namespace Silver::GB;

inline bool _duty_check(u8 duty, u8 wv_count) {
    DebugCheck(duty < 4) << "Invalid duty cycle";

    // Bits  Cyc%   0 1 2 3 4 5 6 7
    // 00  : 12.5%  ________==______
    // 01  : 25%    ________====____
    // 10  : 50%    ____========____
    // 11  : 75%    ========____====
    switch(duty) {
    case 0:  return wv_count == 4;
    case 1:  return wv_count == 4 || wv_count == 5;
    case 2:  return wv_count == 2 || wv_count == 3 || wv_count == 4 || wv_count == 5;
    case 3:  return !(wv_count == 4 || wv_count == 5);
    default: unreachable();
    }
}

APU::APU(bool bootrom_enabled) {
    // TODO: figuire out the best init values.
    registers = {0};
}

APU::~APU() { }

// The wiki Table
// Square 1: Sweep -> Timer -> Duty -> Length Counter -> Envelope -> Mixer
// Square 2:          Timer -> Duty -> Length Counter -> Envelope -> Mixer
// Wave:              Timer -> Wave -> Length Counter -> Volume   -> Mixer
// Noise:             Timer -> LFSR -> Length Counter -> Envelope -> Mixer

// My Function Table
// Square 1: freq_sweep_clock -> timer_clock (duty) -> length_counter_clock -> vol_env_clock -> sample
// Square 2:                     timer_clock (duty) -> length_counter_clock -> vol_env_clock -> sample
// Wave:                         timer_clock (wave) -> length_counter_clock ->                  sample
// Noise:                        timer_clock (LFSR) -> length_counter_clock -> vol_env_clock -> sample

/**
 * Simple Event Flow:
 *
 *  All audio is clocked by the Master Clock which is executed and timed by the Core.
 * this is called upon by the tick function which is executed on every tick of the master clock.
 *
 *  This tick function runs both the Timer and the Frame Sequencer.
 *
 * ...
 *
 *  The audio library utilizes an asynchronous execution system whereupon a callback function
 * is used to queue audio for playback.
 *  In my system, this callback function will play the role of the DAC, sampling the
 * inputs as often as it pleases to generate the proper audio.
 *  The "inputs" to the DAC will take the form of volatile variables so that they may be sampled
 * at any available rate.
 */
bool tick_print_enabled = false;

void APU::tick() {
    // TODO: this is clocked by the DIV register, not the master clock
    // 512 Hz
    if(!(tick_counter % 8192)) {
        bool clock_length_counter = false;
        bool clock_sweep          = false;
        bool clock_vol_env        = false;

        switch(frame_sequence_cntr) {
        case 0: clock_length_counter = true; break;
        case 1: break;
        case 2:
            clock_length_counter = true;
            clock_sweep          = true;
            break;
        case 3: break;
        case 4: clock_length_counter = true; break;
        case 5: break;
        case 6:
            clock_length_counter = true;
            clock_sweep          = true;
            break;
        case 7: clock_vol_env = true; break;
        }

        if(clock_length_counter) {
            length_counter_clock();
        }

        if(clock_sweep) {
            channel_1.clock_freq_sweep();
        }

        if(clock_vol_env) {
            vol_env_clock();
        }

        frame_sequence_cntr++;
        frame_sequence_cntr %= 8;
    }

    // 1048576 Hz
    if(!(tick_counter % 4)) {
        timer_clock(CHANNEL_1);
        timer_clock(CHANNEL_2);
        timer_clock(CHANNEL_3);
    }

    // TODO: should we clock this at full speed, or just reduce the frequency shift?
    timer_clock(CHANNEL_4);

    tick_counter++;
    tick_counter %= 65536;
}

void mix_channel(bool en, u8 u4Vol, float *out) {
    auto volume = (((float)(u4Vol & 0xF) - 7.5f) / 7.5f);
    if(en) {
        *out = (*out + volume) / 2.0f;
    }
}

void APU::sample(float *left, float *right) {
    *left  = 0.0f;
    *right = 0.0f;
    if(snd_en()) {
        if(channel_1.enabled) {
            mix_channel(ch1_L_dac_en(), channel_1.volume_out, left);
            mix_channel(ch1_R_dac_en(), channel_1.volume_out, right);
        }

        if(channel_2.enabled) {
            mix_channel(ch2_L_dac_en(), channel_2.volume_out, left);
            mix_channel(ch2_R_dac_en(), channel_2.volume_out, right);
        }

        if(channel_3.enabled) {
            mix_channel(ch3_L_dac_en(), channel_3.volume_out, left);
            mix_channel(ch3_R_dac_en(), channel_3.volume_out, right);
        }

        if(channel_4.enabled) {
            mix_channel(ch4_L_dac_en(), channel_4.volume_out, left);
            mix_channel(ch4_R_dac_en(), channel_4.volume_out, right);
        }
    }
}

void APU::timer_clock(ChannelId chan) {
    switch(chan) {
    case CHANNEL_1:
        if(channel_1.timer == 0) {
            channel_1.init_timer();

            channel_1.duty_counter++;
            channel_1.duty_counter %= 8;
            auto wav_out         = _duty_check(channel_1.r_wav_patt_duty(), channel_1.duty_counter);

            channel_1.volume_out = wav_out ? channel_1.volume : 0;
        } else {
            channel_1.timer--;
        }
        break;

    case CHANNEL_2:
        if(channel_2.timer == 0) {
            channel_2.init_timer();

            channel_2.duty_counter++;
            channel_2.duty_counter %= 8;
            auto wav_out         = _duty_check(channel_2.r_wav_patt_duty(), channel_2.duty_counter);
            channel_2.volume_out = wav_out ? channel_2.volume : 0;
        } else {
            channel_2.timer--;
        }
        break;

    case CHANNEL_3:
        if(channel_3.timer == 0) {
            channel_3.init_timer();

            channel_3.wave_pos++;
            channel_3.wave_pos %= 32;

            auto low_bit         = channel_3.wave_pos & 1;
            channel_3.volume_out = channel_3.wav_ram[channel_3.wave_pos >> 1] >> (low_bit ? 0 : 4) & 0xF;

            switch(channel_3.r_vol_shift()) {
            case 0: channel_3.volume_out = 0; break;
            case 1: channel_3.volume_out >>= 0; break;
            case 2: channel_3.volume_out >>= 1; break;
            case 3: channel_3.volume_out >>= 2; break;
            }
        } else {
            channel_3.timer--;
        }
        break;

    case CHANNEL_4:
        if(channel_4.timer == 0) {
            channel_4.init_timer();

            channel_4.volume_out = channel_4.next_lfsr_bit() ? channel_4.volume : 0;
        } else {
            channel_4.timer--;
        }
    }
}

void APU::length_counter_clock() {
    channel_1.clock_length_counter(channel_1.r_len_cntr_en());
    channel_2.clock_length_counter(channel_2.r_len_cntr_en());
    channel_3.clock_length_counter(channel_3.r_len_cntr_en());
    channel_4.clock_length_counter(channel_4.r_len_cntr_en());
}

void APU::vol_env_clock() {
    channel_1.clock_volume_envelope();
    channel_2.clock_volume_envelope();
    channel_4.clock_volume_envelope();
}

void APU::trigger(ChannelId chan) {
    // Channel is enabled (see length counter).
    // If length counter is zero, it is set to 64 (256 for wave channel).
    // Frequency timer is reloaded with period.
    // Volume envelope timer is reloaded with period.
    // Channel volume is reloaded from NRx2.

    switch(chan) {
    case CHANNEL_1:
        channel_1.enabled = true;
        channel_1.init_length_counter();
        channel_1.init_timer();
        channel_1.init_volume_envelope(channel_1.r_init_vol_env(), channel_1.r_env_dir(), channel_1.r_env_swp_prd());

        // Square 1's sweep does several things
        channel_1.reset_freq_sweep();
        break;
    case CHANNEL_2:
        channel_2.enabled = true;
        channel_2.init_length_counter();
        channel_2.init_timer();
        channel_2.init_volume_envelope(channel_2.r_init_vol_env(), channel_2.r_env_dir(), channel_2.r_env_swp_prd());
        break;
    case CHANNEL_3:
        channel_3.enabled = true;
        channel_3.init_length_counter();
        channel_3.init_timer();

        // Wave channel's position is set to 0 but sample buffer is NOT refilled.
        channel_3.wave_pos = 0;
        break;
    case CHANNEL_4:
        channel_4.enabled = true;
        channel_4.init_length_counter();
        channel_4.init_timer();
        channel_4.init_volume_envelope(channel_4.r_init_vol_env(), channel_4.r_env_dir(), channel_4.r_env_swp_prd());

        // Noise channel's LFSR bits are all set to 1.
        channel_4.reset_lfsr();
        break;
    }
}

// TODO: all of this can be moved to the IO reg-io wrappers
u8 APU::read_reg(u8 loc) {
    switch(loc) {
    case NR10_REG: return channel_1.registers.NR10 & NR10_READ_MASK;
    case NR11_REG: return channel_1.registers.NR11 & NR11_READ_MASK;
    case NR12_REG: return channel_1.registers.NR12 & NR12_READ_MASK;
    case NR13_REG: return channel_1.registers.NR13 & NR13_READ_MASK;
    case NR14_REG: return channel_1.registers.NR14 & NR14_READ_MASK;

    case NR20_REG: return NR20_DEFAULTS;
    case NR21_REG: return channel_2.registers.NR21 & NR21_READ_MASK;
    case NR22_REG: return channel_2.registers.NR22 & NR22_READ_MASK;
    case NR23_REG: return channel_2.registers.NR23 & NR23_READ_MASK;
    case NR24_REG: return channel_2.registers.NR24 & NR24_READ_MASK;

    case NR30_REG: return channel_3.registers.NR30 & NR30_READ_MASK;
    case NR31_REG: return channel_3.registers.NR31 & NR31_READ_MASK;
    case NR32_REG: return channel_3.registers.NR32 & NR32_READ_MASK;
    case NR33_REG: return channel_3.registers.NR33 & NR33_READ_MASK;
    case NR34_REG: return channel_3.registers.NR34 & NR34_READ_MASK;

    case NR40_REG: return NR40_DEFAULTS;
    case NR41_REG: return channel_4.registers.NR41 & NR41_READ_MASK;
    case NR42_REG: return channel_4.registers.NR42 & NR42_READ_MASK;
    case NR43_REG: return channel_4.registers.NR43 & NR43_READ_MASK;
    case NR44_REG: return channel_4.registers.NR44 & NR44_READ_MASK;

    case NR50_REG: return registers.NR50 & NR50_READ_MASK;
    case NR51_REG: return registers.NR51 & NR51_READ_MASK;
    case NR52_REG: {
        u8 val = registers.NR52 & NR52_READ_MASK;
        if(channel_1.length_counter > 0 || channel_1.r_len_cntr_en()) {
            Bit::set(&val, 0);
        }
        if(channel_2.length_counter > 0 || channel_2.r_len_cntr_en()) {
            Bit::set(&val, 1);
        }
        if(channel_3.length_counter > 0 || channel_3.r_len_cntr_en()) {
            Bit::set(&val, 2);
        }
        if(channel_4.length_counter > 0 || channel_4.r_len_cntr_en()) {
            Bit::set(&val, 3);
        }

        return val;
    };
    default: LogWarn("APU") << "Read from unknown register: " << as_hex(loc); return 0xFF;
    }
}

void APU::write_reg(u8 loc, u8 data) {
    switch(loc) {
    // channel 1 registers
    case NR10_REG: {
        channel_1.registers.NR10  = data & NR10_WRITE_MASK;

        channel_1.sweep_pace      = channel_1.r_sweep_pace();
        channel_1.sweep_dir       = channel_1.r_sweep_dir();
        channel_1.sweep_shift_amt = channel_1.r_sweep_step();
        break;
    }
    case NR11_REG:
        channel_1.registers.NR11 = data & NR11_WRITE_MASK;
        channel_1.length_counter = 64 - channel_1.r_snd_len();
        break;
    case NR12_REG: channel_1.registers.NR12 = data & NR12_WRITE_MASK; break;
    case NR13_REG: channel_1.registers.NR13 = data & NR13_WRITE_MASK; break;
    case NR14_REG:
        channel_1.registers.NR14 = data & NR14_WRITE_MASK;
        if(Bit::test(data, 7)) {
            trigger(CHANNEL_1);
        }
        break;

    // channel 2 registers
    case NR20_REG: break;
    case NR21_REG:
        channel_2.registers.NR21 = data & NR21_WRITE_MASK;
        channel_2.length_counter = 64 - channel_2.r_snd_len();
        break;
    case NR22_REG: channel_2.registers.NR22 = data & NR22_WRITE_MASK; break;
    case NR23_REG: channel_2.registers.NR23 = data & NR23_WRITE_MASK; break;
    case NR24_REG:
        channel_2.registers.NR24 = data & NR24_WRITE_MASK;
        if(Bit::test(data, 7)) {
            trigger(CHANNEL_2);
        }
        break;

    // channel 3 registers
    case NR30_REG: channel_3.registers.NR30 = data & NR30_WRITE_MASK; break;
    case NR31_REG:
        channel_3.registers.NR31 = data & NR31_WRITE_MASK;
        channel_3.length_counter = 256 - channel_3.r_snd_len();
        break;
    case NR32_REG: channel_3.registers.NR32 = data & NR32_WRITE_MASK; break;
    case NR33_REG: channel_3.registers.NR33 = data & NR33_WRITE_MASK; break;
    case NR34_REG:
        channel_3.registers.NR34 = data & NR34_WRITE_MASK;
        if(Bit::test(data, 7)) {
            trigger(CHANNEL_3);
        }
        break;

    // channel 4 registers
    case NR40_REG: break;

    case NR41_REG:
        channel_4.registers.NR41 = data & NR41_WRITE_MASK;
        channel_4.length_counter = 64 - channel_4.r_snd_len();
        break;
    case NR42_REG: channel_4.registers.NR42 = data & NR42_WRITE_MASK; break;
    case NR43_REG:
        channel_4.registers.NR43   = data & NR43_WRITE_MASK;
        channel_4.LFSR_narrow_mode = Bit::test(data, 3);
        break;
    case NR44_REG:
        channel_4.registers.NR44 = data & NR44_WRITE_MASK;
        if(Bit::test(data, 7)) {
            trigger(CHANNEL_4);
        }
        break;

    case NR50_REG: registers.NR50 = data & NR50_WRITE_MASK; break;
    case NR51_REG: registers.NR51 = data & NR51_WRITE_MASK; break;
    case NR52_REG: registers.NR52 = data & NR52_WRITE_MASK; break;
    default:       LogWarn("APU") << "Write to unknown register: " << as_hex(loc); break;
    }
}

u8 APU::read_wavram(u8 loc) {
    DebugCheck(loc < WAVRAM_LEN) << "Tried to read from WAVRAM out of bounds";

    return channel_3.wav_ram[loc];
}

void APU::write_wavram(u8 loc, u8 data) {
    DebugCheck(loc < WAVRAM_LEN) << "Tried to write from WAVRAM out of bounds";

    if(channel_3.r_mstr_en()) {
        LogWarn("APU") << "Tried to write to WAVRAM while channel 3 is enabled";
        return;
    }

    channel_3.wav_ram[loc] = data;
}
