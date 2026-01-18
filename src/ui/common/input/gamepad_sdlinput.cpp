#include <SDL3/SDL.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_joystick.h>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "util/log.hpp"

#include "gamepad.hpp"
#include "manager.hpp"

Silver::Input::HatDirection convertSDLDirection(u8 sdlDirection) {
    switch(sdlDirection) {
    case SDL_HAT_CENTERED:  return Silver::Input::HatDirection::Center;
    case SDL_HAT_UP:        return Silver::Input::HatDirection::North;
    case SDL_HAT_RIGHT:     return Silver::Input::HatDirection::East;
    case SDL_HAT_DOWN:      return Silver::Input::HatDirection::South;
    case SDL_HAT_LEFT:      return Silver::Input::HatDirection::West;
    case SDL_HAT_RIGHTUP:   return Silver::Input::HatDirection::NorthEast;
    case SDL_HAT_RIGHTDOWN: return Silver::Input::HatDirection::SouthEast;
    case SDL_HAT_LEFTUP:    return Silver::Input::HatDirection::NorthWest;
    case SDL_HAT_LEFTDOWN:  return Silver::Input::HatDirection::SouthWest;
    default:                return Silver::Input::HatDirection::Invalid;
    }
}

Silver::Input::AxisDirection convertSDLAxisValue(s16 sdlValue) {
    // TODO: make configurable
    const u16                    axisDeadZone = 13107_u16; // 40%

    Silver::Input::AxisDirection dir;
    u16                          absoluteValue = ::abs(sdlValue);
    if(absoluteValue > axisDeadZone) {
        if(sdlValue > 0) {
            dir = Silver::Input::AxisDirection::Positive;
        } else {
            dir = Silver::Input::AxisDirection::Negative;
        }
    } else {
        dir = Silver::Input::AxisDirection::Center;
    }

    return dir;
}

struct SDLGamepad: virtual public Silver::Gamepad {
    explicit SDLGamepad(SDL_Joystick *joy) :
        dev(joy) { }

    ~SDLGamepad() { SDL_CloseJoystick(this->dev); }

    void getName(std::string &str) override {
        const char *c = SDL_GetJoystickName(this->dev);

        str           = std::string {c};
    }

    std::string getGuid() override {
        SDL_GUID guid = SDL_GetJoystickGUID(this->dev);
        char     guidStr[33];
        SDL_GUIDToString(guid, guidStr, sizeof(guidStr));
        return std::string(guidStr);
    }

    u16 getVendorId() override { return SDL_GetJoystickVendor(this->dev); }

    u16 getProductId() override { return SDL_GetJoystickProduct(this->dev); }

    int getUniqueId() override { return SDL_GetJoystickID(this->dev); }

    u8  getButtonCount() override { return SDL_GetNumJoystickButtons(this->dev); };

    u8  getButton(int idx) override {
        if(idx >= getButtonCount()) {
            return 0;
        }

        return SDL_GetJoystickButton(this->dev, idx);
    };

    u8  getAxisCount() override { return SDL_GetNumJoystickAxes(this->dev); };

    s16 getAxis(int idx) override {
        if(idx >= getAxisCount()) {
            return 0;
        }

        return SDL_GetJoystickAxis(this->dev, idx);
    };

    u8                          getHatCount() override { return SDL_GetNumJoystickHats(this->dev); };

    Silver::Input::HatDirection getHat(int idx) override {
        if(idx >= getHatCount()) {
            return Silver::Input::HatDirection::Invalid;
        }

        u8 direction = SDL_GetJoystickHat(this->dev, idx);
        return convertSDLDirection(direction);
    };

private:
    SDL_Joystick                            *dev;
    std::vector<bool>                        buttonStates;
    std::vector<Silver::Input::HatDirection> hatStates;
    std::vector<u16>                         axisStates;
};

Silver::GamepadManager::GamepadManager() {
    if(!SDL_Init(SDL_INIT_JOYSTICK)) {
        std::cout << "error iniitializing joystick" << SDL_GetError();
        return;
    }

    // SDL_init sets erroneous errors about not finding libudev symbols because it tries to load the symbols in
    // different ways and the first one fails
    SDL_ClearError();

    int             numJoysticks = 0;
    SDL_JoystickID *joystickIDs  = SDL_GetJoysticks(&numJoysticks);

    if(numJoysticks < 0) {
        LogError("GamepadManager/SDLInput") << "error getting num joysticks: " << SDL_GetError();
        return;
    }

    for(int i = 0; i < numJoysticks; i++) {
        this->addDevice(joystickIDs[i]);
    }

    SDL_free(joystickIDs);
}

Silver::GamepadManager::~GamepadManager() = default;

void Silver::GamepadManager::getAvailableGamepads(std::vector<std::shared_ptr<Silver::Gamepad>> &vec) {
    std::copy(this->devices.begin(), this->devices.end(), vec.begin());
}

constexpr uint minEventType = SDL_EVENT_JOYSTICK_AXIS_MOTION;
constexpr uint maxEventType = SDL_EVENT_JOYSTICK_REMOVED;

void           Silver::GamepadManager::updateGamepads(const std::shared_ptr<Silver::Input::InputManager> &input) {
    std::array<SDL_Event, 16> events {};
    int                       numEvents = 0;

    do {
        SDL_PumpEvents();
        numEvents = SDL_PeepEvents(
                events.data(), static_cast<int>(events.size()), SDL_GETEVENT, minEventType, maxEventType);

        if(numEvents < 0) {
            LogError("GamepadManager/SDLInput") << "error peeping events: " << SDL_GetError();
            return;
        }

        if(numEvents == 0) {
            break;
        }

        for(int i = 0; i < numEvents; i++) {
            this->processEvent(&events[i], input);
        }
    } while(numEvents > 0);
}

void Silver::GamepadManager::processEvent(void *eventPtr, const std::shared_ptr<Input::InputManager> &input) {
    auto *event = static_cast<SDL_Event *>(eventPtr);
    switch(event->type) {
    case SDL_EVENT_JOYSTICK_AXIS_MOTION: {
        Input::AxisDirection direction = convertSDLAxisValue(event->jaxis.value);

        input->sendInput(
                Silver::Input::makeGamepadAxisInput(event->jaxis.which, event->jaxis.axis, direction),
                direction != Input::AxisDirection::Center);
        break;
    }

    case SDL_EVENT_JOYSTICK_HAT_MOTION: {
        auto direction = convertSDLDirection(event->jhat.value);
        if(direction == Input::HatDirection::Invalid) {
            break;
        }

        input->sendInput(
                Silver::Input::makeGamepadHatInput(event->jhat.which, event->jhat.hat, direction),
                direction != Input::HatDirection::Center);
        break;
    }

    case SDL_EVENT_JOYSTICK_BUTTON_DOWN:
    case SDL_EVENT_JOYSTICK_BUTTON_UP:   {
        input->sendInput(
                Silver::Input::makeGamepadButtonInput(event->jbutton.which, event->jbutton.button),
                event->jbutton.down);
        break;
    }

    case SDL_EVENT_JOYSTICK_ADDED: this->addDevice(event->jdevice.which); break;

    case SDL_EVENT_JOYSTICK_REMOVED:
        this->removeDevice(event->jdevice.which);
        break;

        // case SDL_JOYBALLMOTION:
        // case SDL_JOYBATTERYUPDATED:
    }
}

std::string Silver::GamepadManager::getGuidForId(Silver::Gamepad::UniqueId uniqueId) {
    for(const auto &dev : devices) {
        if(dev->getUniqueId() == uniqueId) {
            return dev->getGuid();
        }
    }
    return "";
}

std::optional<Silver::Gamepad::UniqueId> Silver::GamepadManager::getIdForGuid(const std::string &guid) {
    for(const auto &dev : devices) {
        if(dev->getGuid() == guid) {
            return dev->getUniqueId();
        }
    }
    return std::nullopt;
}

void Silver::GamepadManager::addDevice(Silver::Gamepad::UniqueId deviceId) {
    SDL_Joystick *joy = SDL_OpenJoystick(deviceId);
    if(!joy) {
        LogError("GamepadManager/SDLInput") << "Failed to open joystick " << deviceId << ": " << SDL_GetError();
        return;
    }

    LogInfo("GamepadManager/SDLInput") << "Added joystick: " << SDL_GetJoystickName(joy);

    this->devices.emplace_back(std::make_shared<SDLGamepad>(joy));
}

void Silver::GamepadManager::removeDevice(Silver::Gamepad::UniqueId uniqueId) {
    auto removed_cnt
            = std::erase_if(this->devices, [uniqueId](const std::shared_ptr<Silver::Gamepad> &gamepad) -> bool {
                  return gamepad->getUniqueId() == uniqueId;
              });

    if(removed_cnt > 0) {
        LogInfo("GamepadManager/SDLInput") << "Removed joystick: " << uniqueId;
    } else {
        LogWarn("GamepadManager/SDLInput") << "Tried to remove unknown joystick: " << uniqueId;
    }
}
