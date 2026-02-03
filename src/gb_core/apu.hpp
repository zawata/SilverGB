#pragma once

#include "util/bit.hpp"
#include "util/log.hpp"
#include "util/types/primitives.hpp"

namespace Silver::GB {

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

        [[nodiscard]] virtual bool r_len_cntr_en() const = 0;

        bool                       enabled;
        u8                         volume_out;

        // volume envelope (1, 2, 4)
        u8                         volume;
        bool                       env_enabled;
        u8                         period_len;
        u8                         period_counter;
        bool                       increment;

        void                       init_volume_envelope(u8 init_vol, bool dir, u8 period_len) {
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

            struct {
                u8 NR10;
                u8 NR11;
                u8 NR12;
                u8 NR13;
                u8 NR14;
            } registers;

#define reg(X) (registers.X)
            [[nodiscard]] inline u8   r_sweep_pace() const { return (reg(NR10) >> 4) & 7; }
            [[nodiscard]] inline u8   r_sweep_dir() const { return Bit::test(reg(NR10), 3); }
            [[nodiscard]] inline u8   r_sweep_step() const { return reg(NR10) & 7; }

            [[nodiscard]] inline u8   r_wav_patt_duty() const { return reg(NR11) >> 6; }
            [[nodiscard]] inline u8   r_snd_len() const { return reg(NR11) & 0x1F; }

            [[nodiscard]] inline u8   r_init_vol_env() const { return reg(NR12) >> 4; }
            [[nodiscard]] inline u8   r_env_dir() const { return Bit::test(reg(NR12), 3); }
            [[nodiscard]] inline u8   r_env_swp_prd() const { return reg(NR12) & 0x7; }
            [[nodiscard]] inline u16  r_period() const { return reg(NR13) | ((u16)(reg(NR14) & 0x7) << 8); }

            [[nodiscard]] inline bool r_len_cntr_en() const override { return Bit::test(reg(NR14), 6); }
#undef reg

            void init_timer() { this->timer = 2048 - this->freq_shadow; }

            u8   sweep_counter;
            bool sweep_enabled;

            u16  freq_shadow;
            u8   sweep_pace;
            bool sweep_dir;
            u8   sweep_shift_amt;

            void reset_freq_sweep() {
                freq_shadow   = r_period();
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
                        this->timer = 2048 - (this->freq_shadow = new_freq);
                        if(calc_sweep_freq() > 0x7FF) {
                            enabled = false;
                        }
                    }
                } else {
                    sweep_counter--;
                }
            }
        } channel_1;

        /**
         * Channel 2
         **/
        struct Channel2: public APUChannel {
            Channel2() :
                APUChannel(ChannelId::CHANNEL_2) { }

            struct {
                // u8 NR20; // unused
                u8 NR21;
                u8 NR22;
                u8 NR23;
                u8 NR24;
            } registers;

#define reg(X) (registers.X)
            [[nodiscard]] inline u8   r_wav_patt_duty() const { return reg(NR21) >> 6; }
            [[nodiscard]] inline u8   r_snd_len() const { return reg(NR21) & 0x1F; }

            [[nodiscard]] inline u8   r_init_vol_env() const { return reg(NR22) >> 4; }
            [[nodiscard]] inline u8   r_env_dir() const { return Bit::test(reg(NR22), 3); }
            [[nodiscard]] inline u8   r_env_swp_prd() const { return reg(NR22) & 0x7; }

            [[nodiscard]] inline u16  r_period() const { return reg(NR23) | ((u16)(reg(NR24) & 0x7) << 8); }

            [[nodiscard]] inline bool r_len_cntr_en() const override { return Bit::test(reg(NR24), 6); }
#undef reg

            void init_timer() { this->timer = 2048 - r_period(); }

        } channel_2;

        /**
         * Channel 3
         **/
        struct Channel3: public APUChannel {
            Channel3() :
                APUChannel(ChannelId::CHANNEL_3) { }

            struct {
                u8 NR30;
                u8 NR31;
                u8 NR32;
                u8 NR33;
                u8 NR34;
            } registers;

#define reg(X) (registers.X)
            [[nodiscard]] inline u8   r_mstr_en() const { return Bit::test(reg(NR30), 7); }

            [[nodiscard]] inline u8   r_snd_len() const { return reg(NR31); }

            [[nodiscard]] inline u8   r_vol_shift() const { return (reg(NR32) >> 5) & 3; }
            [[nodiscard]] inline u16  r_period() const { return reg(NR33) | ((u16)(reg(NR34) & 0x7) << 8); }

            [[nodiscard]] inline bool r_len_cntr_en() const override { return Bit::test(reg(NR34), 6); }
#undef reg

            void init_timer() { this->timer = 2048 - r_period(); }

            // wave pattern generator (3)
            u8   wave_pos;
            u8   wav_ram[WAVRAM_LEN];
        } channel_3;

        /**
         * channel 4
         **/
        struct Channel4: public APUChannel {
            Channel4() :
                APUChannel(ChannelId::CHANNEL_4) { }

            struct {
                // u8 NR40; // unused
                u8 NR41;
                u8 NR42;
                u8 NR43;
                u8 NR44;
            } registers;

#define reg(X) (registers.X)
            [[nodiscard]] inline u8   r_wav_patt_duty() const { return reg(NR41) >> 6; }
            [[nodiscard]] inline u8   r_snd_len() const { return reg(NR41) & 0x1F; }

            [[nodiscard]] inline u8   r_init_vol_env() const { return reg(NR42) >> 4; }
            [[nodiscard]] inline u8   r_env_dir() const { return Bit::test(reg(NR42), 3); }
            [[nodiscard]] inline u8   r_env_swp_prd() const { return reg(NR42) & 0x7; }

            [[nodiscard]] inline u8   r_shft_freq() const { return (reg(NR43) >> 4) & 0xF; }
            // [[nodiscard]] inline u8   r_reg_width() const { return Bit::test(reg(NR43), 3); }
            [[nodiscard]] inline u8   r_div_ratio() const { return reg(NR43) & 7; }

            [[nodiscard]] inline bool r_len_cntr_en() const override { return Bit::test(reg(NR44), 6); }
#undef reg

            static inline u8 getDivisor(u8 i) {
                DebugCheck(i < 8) << "Divisor index out of range";
                const u8 t[8] = {8, 16, 32, 48, 64, 80, 96, 112};
                return t[i];
            }

            void init_timer() { this->timer = (getDivisor(r_div_ratio()) << (r_shft_freq())); }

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

/**
 *Control
 **/
#define reg(X) (registers.X)
        [[nodiscard]] inline u8   master_vol_left() const { return reg(NR50) & 0x7; }
        [[nodiscard]] inline bool master_vol_left_vin_en() const { return Bit::test(reg(NR50), 3); }
        [[nodiscard]] inline u8   master_vol_right() const { return (reg(NR50) >> 4) & 0x7; }
        [[nodiscard]] inline bool master_vol_right_vin_en() const { return Bit::test(reg(NR50), 7); }

        [[nodiscard]] inline bool ch1_L_dac_en() const { return Bit::test(reg(NR51), 4); }
        [[nodiscard]] inline bool ch1_R_dac_en() const { return Bit::test(reg(NR51), 0); }
        [[nodiscard]] inline bool ch2_L_dac_en() const { return Bit::test(reg(NR51), 5); }
        [[nodiscard]] inline bool ch2_R_dac_en() const { return Bit::test(reg(NR51), 1); }
        [[nodiscard]] inline bool ch3_L_dac_en() const { return Bit::test(reg(NR51), 6); }
        [[nodiscard]] inline bool ch3_R_dac_en() const { return Bit::test(reg(NR51), 2); }
        [[nodiscard]] inline bool ch4_L_dac_en() const { return Bit::test(reg(NR51), 7); }
        [[nodiscard]] inline bool ch4_R_dac_en() const { return Bit::test(reg(NR51), 3); }

        [[nodiscard]] inline bool snd_en() const { return Bit::test(reg(NR52), 7); }
#undef reg

        struct {
            u8 NR50;
            u8 NR51;
            u8 NR52;
        } registers;

        void timer_clock(ChannelId chan);
        void length_counter_clock();
        void vol_env_clock();
        void trigger(ChannelId chan);
    };

} // namespace Silver::GB