#include "audio.hpp"

#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_init.h>
#include <vector>

#include "util/log.hpp"

#include "common/core.hpp"

// SDL Audio Spec
static const SDL_AudioSpec desired = {
    .format   = SDL_AUDIO_F32,
    .channels = CHANNEL_CNT,
    .freq     = SAMPLE_RATE,
};

// Context struct to hide SDL types from header
struct SDLAudioManagerContext {
    SDL_AudioDeviceID                        audio_device;
    SDL_AudioStream                         *audio_stream;
    std::shared_ptr<Silver::IEmulatorCore>   core;
    std::vector<Silver::Audio::Frame<float>> audio_frame_buffer;
    std::vector<float>                       internal_buffer;
};

// Callback function
extern "C" void _audio_callback(void *userdata, SDL_AudioStream *stream, int additional, int total_requested_bytes) {
    auto context = static_cast<SDLAudioManagerContext *>(userdata);
    if(!context || !context->core) {
        return;
    }

    auto required_samples = (additional / CHANNEL_CNT) / sizeof(float);

    if(context->audio_frame_buffer.size() < required_samples) {
        context->internal_buffer.resize(required_samples);
    }

    context->audio_frame_buffer.clear();
    context->core->do_audio_callback(context->audio_frame_buffer, required_samples);

    if(context->audio_frame_buffer.size() != required_samples) {
        LogWarn("AudioManager") << "Core provided unexpected number of audio samples ("
                                << context->audio_frame_buffer.size() << ") than requested (" << required_samples
                                << ").";
        return;
    }

    context->internal_buffer.clear();
    for(auto &frame : context->audio_frame_buffer) {
        context->internal_buffer.push_back(frame.left);
        context->internal_buffer.push_back(frame.right);
    }

    if(context->internal_buffer.size() != (size_t)(additional / sizeof(float))) {
        LogError("AudioManager") << "Internal audio buffer size mismatch: " << context->internal_buffer.size()
                                 << " != " << (additional / sizeof(float));
    }

    auto succeeded = SDL_PutAudioStreamData(stream, context->internal_buffer.data(), additional);
    if(!succeeded) {
        LogError("AudioManager") << "PutAudioStreamData failed: " << SDL_GetError();
    }
}

Silver::AudioManager::AudioManager() :
    core(nullptr) {
    if(!SDL_Init(SDL_INIT_AUDIO)) {
        LogError("AudioManager/SDLAudio") << "Failed to init SDL Audio: " << SDL_GetError();
    }

    auto context          = new SDLAudioManagerContext {0, nullptr, nullptr, {}};

    context->audio_stream = SDL_CreateAudioStream(&desired, &desired);
    if(context->audio_stream == nullptr) {
        LogError("AudioManager/SDLAudio") << "Failed to open audio stream: " << SDL_GetError();
    }

    this->audio_dev = context;

    // Set default device initially (nullptr ID)
    set_audio_device(std::nullopt);
}

Silver::AudioManager::~AudioManager() {
    auto context = static_cast<SDLAudioManagerContext *>(this->audio_dev);
    if(context) {
        if(context->audio_device) {
            SDL_CloseAudioDevice(context->audio_device);
        }
        if(context->audio_stream) {
            SDL_DestroyAudioStream(context->audio_stream);
        }
        delete context;
    }
}

void Silver::AudioManager::set_core(std::shared_ptr<Silver::IEmulatorCore> const &core) {
    if(this->core) {
        LogWarn("AudioManager/SDLAudio") << "AudioManager core is being replaced!";
    }

    this->core   = core;
    auto context = static_cast<SDLAudioManagerContext *>(this->audio_dev);

    if(context) {
        context->core = core;
        if(context->audio_stream && core) {
            SDL_SetAudioStreamGetCallback(context->audio_stream, _audio_callback, context);
        }
    }
}

void Silver::AudioManager::set_audio_device(std::optional<Silver::AudioDevice> const &maybe_dev) {
    auto context = static_cast<SDLAudioManagerContext *>(this->audio_dev);
    if(!context || !context->audio_stream) {
        return;
    }

    if(context->audio_device) {
        SDL_CloseAudioDevice(context->audio_device);
        context->audio_device = 0;
    }

    SDL_AudioDeviceID dev_id = maybe_dev.has_value()
                                     ? SDL_OpenAudioDevice((SDL_AudioDeviceID)(uintptr_t)maybe_dev->id, &desired)
                                     : SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &desired);

    if(dev_id == 0) {
        LogError("AudioManager/SDLAudio") << "Failed to open audio device: " << SDL_GetError();
        return;
    }

    if(!SDL_BindAudioStream(dev_id, context->audio_stream)) {
        LogError("AudioManager/SDLAudio") << "Failed to bind audio stream: " << SDL_GetError();
        return;
    }

    LogInfo("AudioManager/SDLAudio") << "Using audio device: " << (maybe_dev.has_value() ? maybe_dev->name : "Default");

    context->audio_device = dev_id;
}

std::vector<Silver::AudioDevice> Silver::AudioManager::get_audio_devices() {
    std::vector<Silver::AudioDevice> devices;

    int                              num_devices = 0;
    auto                             devices_ptr = SDL_GetAudioPlaybackDevices(&num_devices);
    if(devices_ptr == nullptr) {
        // No devices or error
        // SDL_GetError() might be set if it's an error, or just no devices.
        return devices;
    }

    for(int i = 0; i < num_devices; i++) {
        Silver::AudioDevice device;
        device.id   = (void *)(uintptr_t)devices_ptr[i];
        device.name = SDL_GetAudioDeviceName(devices_ptr[i]);
        devices.push_back(device);

        LogInfo("AudioManager/SDLAudio") << "Found audio device: " << device.name;
    }

    SDL_free(devices_ptr);

    return devices;
}

void Silver::AudioManager::start_audio() {
    auto context = static_cast<SDLAudioManagerContext *>(this->audio_dev);
    if(context && context->audio_device) {
        SDL_ResumeAudioDevice(context->audio_device);
    }
}

void Silver::AudioManager::stop_audio() {
    auto context = static_cast<SDLAudioManagerContext *>(this->audio_dev);
    if(context && context->audio_device) {
        SDL_PauseAudioDevice(context->audio_device);
    }
}

void Silver::AudioManager::set_volume(float volume) {
    auto context = static_cast<SDLAudioManagerContext *>(this->audio_dev);
    if(context && context->audio_stream) {
        SDL_SetAudioStreamGain(context->audio_stream, volume);
    }
}
