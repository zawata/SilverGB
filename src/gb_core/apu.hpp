#pragma once

#include "util/bit.hpp"
#include "util/log.hpp"
#include "util/types/primitives.hpp"

#define WAVRAM_LEN 16
enum ChannelId {
    CHANNEL_1 = 0,
    CHANNEL_2 = 1,
    CHANNEL_3 = 2,
    CHANNEL_4 = 3,
};

struct APUChannel {
    ChannelId channel_id;

    explicit APUChannel(ChannelId channel_id) :
        channel_id(channel_id) { }

    bool enabled;
    u8   volume_out;

    // volume envelope (1, 2, 4)
    u8   volume;
    bool env_enabled;
    u8   period_len;
    u8   period_counter;
    bool increment;

    void init_volume_envelope(u8 init_vol, bool dir, u8 period_len) {
        DebugCheck(channel_id != ChannelId::CHANNEL_3) << "Volume envelope not supported on channel 3";

        this->volume         = init_vol;
        this->env_enabled    = period_len > 0;
        this->period_len     = period_len;
        this->period_counter = period_len;
        this->increment      = dir;
    }

    void clock_volume_envelope() {
        DebugCheck(channel_id != ChannelId::CHANNEL_3) << "Volume envelope not supported on channel 3";

        if(this->env_enabled) {
            if(this->period_counter == 0) {
                this->period_counter = this->period_len;
                if(this->increment) {
                    if(this->volume < 0xF) {
                        this->volume++;
                    } else {
                        this->env_enabled = false;
                    }
                } else {
                    if(this->volume > 0) {
                        this->volume--;
                    } else {
                        this->env_enabled = false;
                    }
                }
            } else {
                this->period_counter--;
            }
        }
    }

    // timer (1, 2, 3, 4)
    u16  timer;

    void init_timer(u16 raw_freq) {
        DebugCheck(raw_freq < 2048) << "Frequency out of range";

        this->timer = 2048 - raw_freq;
    }

    // length counter (1, 2, 3, 4)
    int  length_counter;

    void init_length_counter() {
        if(this->length_counter == 0) {
            if(channel_id == ChannelId::CHANNEL_3) {
                this->length_counter = 256;
            } else {
                this->length_counter = 64;
            }
        }
    }

    void clock_length_counter(bool enabled) {
        if(this->length_counter && enabled) {
            this->length_counter--;
            if(!this->length_counter) {
                this->enabled = false;
            }
        }
    }

    // duty cycle generator (1, 2)
    u8 duty_counter;
};

class IO_Bus;

class APU {
    friend IO_Bus;

public:
    explicit APU(bool bootrom_enabled);
    ~APU();

    void tick();

    void sample(float *left, float *right);

    u8   read_reg(u8 loc);
    void write_reg(u8 loc, u8 data);

    u8   read_wavram(u8 loc);
    void write_wavram(u8 loc, u8 data);

private:
    u32 tick_counter        = 0;
    u16 frame_sequence_cntr = 0;

    struct Channel1: public APUChannel {
        Channel1() :
            APUChannel(ChannelId::CHANNEL_1) { }

        void init_timer() { this->timer = 2048 - this->freq_shadow; }

        u8   sweep_counter;
        bool sweep_enabled;

        u16  freq_shadow;
        u8   sweep_pace;
        bool sweep_dir;
        u8   sweep_shift_amt;

        void reset_freq_sweep(u16 raw_freq) {
            LogDebug("APU") << "Resetting freq sweep: pace=" << (int)sweep_pace
                            << " dir=" << (this->sweep_dir ? "decrease" : "increase")
                            << " shift=" << (int)sweep_shift_amt;
            freq_shadow   = raw_freq;
            sweep_enabled = sweep_pace > 0 || sweep_shift_amt > 0;
            sweep_counter = 0;

            if(sweep_shift_amt > 0) {
                if(calc_sweep_freq() > 0x7FF) {
                    enabled = false;
                }
            }
        }

        u16 calc_sweep_freq() const {
            u16 delta = (this->freq_shadow >> this->sweep_shift_amt) * (this->sweep_dir ? -1 : 1);
            return this->freq_shadow + delta;
        }

        void clock_freq_sweep() {
            if(!sweep_enabled || sweep_pace <= 0) {
                return;
            }

            if(sweep_counter == 0) {
                sweep_counter = sweep_pace;

                u16 new_freq  = calc_sweep_freq();

                if(new_freq <= 0x7FF && sweep_shift_amt > 0) {
                    LogDebug("APU") << "Applying freq sweep: old_freq=" << this->freq_shadow
                                    << " new_freq=" << new_freq;
                    this->timer = 2048 - (this->freq_shadow = new_freq);
                    if(calc_sweep_freq() > 0x7FF) {
                        LogDebug("APU") << "Disabling channel 1 due to freq overflow on 2nd calc";
                        enabled = false;
                    }
                }
            } else {
                sweep_counter--;
            }
        }
    } channel_1;

#define reg(X) (registers.X)
    inline u8   ch1_sweep_pace() { return (reg(NR10) >> 4) & 7; }
    inline u8   ch1_sweep_dir() { return Bit::test(reg(NR10), 3); }
    inline u8   ch1_sweep_step() { return reg(NR10) & 7; }

    inline u8   ch1_wav_patt_duty() { return reg(NR11) >> 6; }
    inline u8   ch1_snd_len() { return reg(NR11) & 0x1F; }

    inline u8   ch1_init_vol_env() { return reg(NR12) >> 4; }
    inline u8   ch1_env_dir() { return Bit::test(reg(NR12), 3); }
    inline u8   ch1_env_swp_prd() { return reg(NR12) & 0x7; }

    inline u16  ch1_period() { return reg(NR13) | ((u16)(reg(NR14) & 0x7) << 8); }

    inline bool ch1_len_cntr_en() { return Bit::test(reg(NR14), 6); }
#undef reg

    /**
     * Channel 2
     **/
    struct Channel2: public APUChannel {
        Channel2() :
            APUChannel(ChannelId::CHANNEL_2) { }
    } channel_2;

#define reg(X) (registers.X)
    inline u8  ch2_wav_patt_duty() { return reg(NR21) >> 6; }
    inline u8  ch2_snd_len() { return reg(NR21) & 0x1F; }

    inline u8  ch2_init_vol_env() { return reg(NR22) >> 4; }
    inline u8  ch2_env_dir() { return Bit::test(reg(NR22), 3); }
    inline u8  ch2_env_swp_prd() { return reg(NR22) & 0x7; }

    inline u16 ch2_period() { return reg(NR23) | ((u16)(reg(NR24) & 0x7) << 8); }

    inline u8  ch2_len_cntr_en() { return Bit::test(reg(NR24), 6); }
#undef reg

    /**
     * Channel 3
     **/
    struct Channel3: public APUChannel {
        Channel3() :
            APUChannel(ChannelId::CHANNEL_3) { }

        // wave pattern generator (3)
        u8 wave_pos;
    } channel_3;

#define reg(X) (registers.X)
    inline u8   ch3_mstr_en() { return Bit::test(reg(NR30), 7); }

    inline u8   ch3_snd_len() { return reg(NR31); }

    inline u8   ch3_vol_shift() { return (reg(NR32) >> 5) & 3; }

    inline u16  ch3_period() { return reg(NR33) | ((u16)(reg(NR34) & 0x7) << 8); }

    inline bool ch3_len_cntr_en() { return Bit::test(reg(NR34), 6); }
#undef reg

    /**
     * channel 4
     **/
    struct Channel4: public APUChannel {
        Channel4() :
            APUChannel(ChannelId::CHANNEL_4) { }

        void init_timer(u8 div_ratio, u8 shift_freq) { this->timer = (APU::getDivisor(div_ratio) << (shift_freq)); }

        u16  LFSR_REG;
        bool LFSR_narrow_mode;

        void reset_lfsr() { this->LFSR_REG = 0x7FFF; }

        bool next_lfsr_bit() {
            bool bit0 = Bit::test(this->LFSR_REG, 0);
            bool bit1 = Bit::test(this->LFSR_REG, 1);
            bool r    = bit0 ^ bit1;

            if(this->LFSR_narrow_mode) {
                // 7-bit mode
                Bit::set_or_reset(&this->LFSR_REG, 7, r);
            }

            // 15-bit mode
            Bit::set_or_reset(&this->LFSR_REG, 15, r);

            this->LFSR_REG >>= 1;
            return Bit::test(this->LFSR_REG, 0);
        }
    } channel_4;

#define reg(X) (registers.X)
    inline u8   ch4_wav_patt_duty() { return reg(NR41) >> 6; }
    inline u8   ch4_snd_len() { return reg(NR41) & 0x1F; }

    inline u8   ch4_init_vol_env() { return reg(NR42) >> 4; }
    inline u8   ch4_env_dir() { return Bit::test(reg(NR42), 3); }
    inline u8   ch4_env_swp_prd() { return reg(NR42) & 0x7; }

    inline u8   ch4_shft_freq() { return (reg(NR43) >> 4) & 0xF; }
    // inline u8   ch4_reg_width() { return Bit::test(reg(NR43), 3); }
    inline u8   ch4_div_ratio() { return reg(NR43) & 7; }

    inline bool ch4_len_cntr_en() { return Bit::test(reg(NR44), 6); }
#undef reg

/**
 *Control
 **/
#define reg(X) (registers.X)
    inline u8   master_vol_left() { return reg(NR50) & 0x7; }
    inline bool master_vol_left_vin_en() { return Bit::test(reg(NR50), 3); }
    inline u8   master_vol_right() { return (reg(NR50) >> 4) & 0x7; }
    inline bool master_vol_right_vin_en() { return Bit::test(reg(NR50), 7); }

    inline bool ch1_L_dac_en() { return Bit::test(reg(NR51), 4); }
    inline bool ch1_R_dac_en() { return Bit::test(reg(NR51), 0); }
    inline bool ch2_L_dac_en() { return Bit::test(reg(NR51), 5); }
    inline bool ch2_R_dac_en() { return Bit::test(reg(NR51), 1); }
    inline bool ch3_L_dac_en() { return Bit::test(reg(NR51), 6); }
    inline bool ch3_R_dac_en() { return Bit::test(reg(NR51), 2); }
    inline bool ch4_L_dac_en() { return Bit::test(reg(NR51), 7); }
    inline bool ch4_R_dac_en() { return Bit::test(reg(NR51), 3); }

    inline bool snd_en() { return Bit::test(reg(NR52), 7); }
#undef reg

    struct __registers {
        u8 NR10;
        u8 NR11;
        u8 NR12;
        u8 NR13;
        u8 NR14;

        u8 NR20; // unused
        u8 NR21;
        u8 NR22;
        u8 NR23;
        u8 NR24;

        u8 NR30;
        u8 NR31;
        u8 NR32;
        u8 NR33;
        u8 NR34;

        u8 NR40; // unused
        u8 NR41;
        u8 NR42;
        u8 NR43;
        u8 NR44;

        u8 NR50;
        u8 NR51;
        u8 NR52;
    } registers;

    u8               wav_ram[WAVRAM_LEN];

    static inline u8 getDivisor(u8 i) {
        DebugCheck(i < 8) << "Divisor index out of range";
        const u8 t[8] = {8, 16, 32, 48, 64, 80, 96, 112};
        return t[i];
    }

    void timer_clock(ChannelId chan);
    void length_counter_clock(ChannelId chan);
    void vol_env_clock(ChannelId chan);
    void trigger(ChannelId chan);
};