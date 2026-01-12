#include "audio.hpp"

#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_init.h>

#include "gb_core/core.hpp"

#include "util/log.hpp"

// SDL Audio Spec
static const SDL_AudioSpec desired = {
    .format   = SDL_AUDIO_F32,
    .channels = CHANNEL_CNT,
    .freq     = SAMPLE_RATE,
};

// Context struct to hide SDL types from header
struct SDLAudioManagerContext {
    SDL_AudioDeviceID audio_device;
    SDL_AudioStream  *audio_stream;
};

// Global stream buffer for callback
static std::vector<u8> stream_buf;

// Callback function
extern "C" void        _audio_callback(void *userdata, SDL_AudioStream *stream, int additional, int total) {
    auto core = static_cast<Silver::Core *>(userdata);
    if(!core) {
        return;
    }

    if(stream_buf.size() < (size_t)(additional * 4)) {
        stream_buf.resize(additional * 4);
    }

    // Core generates audio into float buffer
    // 'additional' is number of bytes requested? No, SDL3 callback semantic:
    // "additional" is approximately how many more bytes of data are needed.

    // Core::do_audio_callback takes (float *buff, int copy_cnt) where copy_cnt is number of samples (floats)
    // additional is bytes.
    int samples_needed = additional / sizeof(float);

    core->do_audio_callback((float *)stream_buf.data(), samples_needed);

    auto succeeded = SDL_PutAudioStreamData(stream, stream_buf.data(), additional);
    if(!succeeded) {
        LogError("AudioManager") << "PutAudioStreamData failed: " << SDL_GetError();
    }
}

Silver::AudioManager::AudioManager() :
    core(nullptr) {
    if(!SDL_Init(SDL_INIT_AUDIO)) {
        LogError("AudioManager/SDLAudio") << "Failed to init SDL Audio: " << SDL_GetError();
    }

    auto context          = new SDLAudioManagerContext {0, nullptr};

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
    // SDL_QuitSubSystem(SDL_INIT_AUDIO); // Optional, usually handled by main quit
}

void Silver::AudioManager::set_core(std::shared_ptr<Silver::Core> core) {
    this->core   = core;
    auto context = static_cast<SDLAudioManagerContext *>(this->audio_dev);

    if(context && context->audio_stream && core) {
        SDL_SetAudioStreamGetCallback(context->audio_stream, _audio_callback, static_cast<void *>(core.get()));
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

// Unused methods required by interface/linker if declared in header but not implemented?

void Silver::AudioManager::create_stream(std::optional<Silver::AudioDevice> const &device) { set_audio_device(device); }

void Silver::AudioManager::close_stream() { stop_audio(); }
