#pragma once

#include <memory>

#include "gb_core/core.hpp"

#define SAMPLE_RATE 48000
#define CHANNEL_CNT 2

namespace Silver {

    struct AudioDevice {
        void       *id;
        std::string name;
    };

    struct AudioManager {
        AudioManager();
        ~AudioManager();

        // No longer a static factory, use constructor
        // static AudioManager     *init_audio(std::shared_ptr<Silver::Core> core);

        void                          set_core(std::shared_ptr<Silver::Core> const &core);

        void                          start_audio();
        void                          stop_audio();
        void                          set_volume(float volume);

        std::vector<AudioDevice>      get_audio_devices();
        void                          set_audio_device(std::optional<Silver::AudioDevice> const &maybe_dev);

        std::shared_ptr<Silver::Core> core;
        void                         *audio_dev;
    };

} // namespace Silver
