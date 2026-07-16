#pragma once

#include <array>
#include <cassert>
#include <chrono>
#include <functional>
#include <optional>
#include <unordered_map>
#include <vector>

#include "common/core.hpp"

#include "util/event_emitter.hpp"
#include "util/log.hpp"

namespace Silver::Input {
    enum class InputSource : uint8_t { None = 0, Keyboard, Gamepad };
    enum class GamepadInputType : uint8_t { Button = 0, Axis, Hat };

    enum class HatDirection {
        Invalid = -1,
        Center  = 0,
        North,
        NorthEast,
        East,
        SouthEast,
        South,
        SouthWest,
        West,
        NorthWest,
        End
    };

    enum class AxisDirection { Invalid = -1, Center = 0, Positive, Negative, End };

    struct GenericInput {
        u64              id = 0;

        [[nodiscard]] bool             isKeyboard() const { return (id >> 62) == (uint64_t)InputSource::Keyboard; }
        [[nodiscard]] bool             isGamepad() const { return (id >> 62) == (uint64_t)InputSource::Gamepad; }

        [[nodiscard]] GamepadInputType gamepadType() const { return static_cast<GamepadInputType>((id >> 60) & 0x03); }

        [[nodiscard]] int              deviceIdx() const {
            if(!isGamepad()) {
                return 0;
            }
            return static_cast<int>((id >> 32) & 0x0FFFFFFF);
        }

        [[nodiscard]] int inputIdx() const {
            if(isKeyboard()) {
                return static_cast<int>(id & 0xFFFFFFFF);
            }
            return static_cast<int>((id >> 8) & 0x00FFFFFF);
        }

        [[nodiscard]] int direction() const {
            if(!isGamepad()) {
                return 0;
            }
            return static_cast<int>(id & 0xFF);
        }

        [[nodiscard]] GenericInput getBase() const {
            if(isGamepad() && (gamepadType() == GamepadInputType::Axis || gamepadType() == GamepadInputType::Hat)) {
                return {id & ~0xFFULL};
            }
            return *this;
        }

        bool operator== (const GenericInput &other) const { return id == other.id; }
        bool operator!= (const GenericInput &other) const { return id != other.id; }
    };
} // namespace Silver::Input

// these must exist outside any namespaces, before their usage in a hashtable, and after the struct definitions
template<>
struct std::hash<Silver::Input::GenericInput> {
    std::size_t operator() (const Silver::Input::GenericInput &k) const { return std::hash<uint64_t>()(k.id); }
};

namespace Silver::Input {
    enum class Button { None = 0, A, B, Start, Select, Up, Down, Left, Right, End };
    constexpr const int BUTTON_COUNT = static_cast<int>(Button::End) - 1;

    extern const char  *getButtonName(Button button);
    extern const char  *getHatDirectionName(HatDirection);
    extern const char  *getAxisDirectionName(AxisDirection);

    std::string         getInputDescription(const GenericInput &input);

    inline GenericInput makeKeyboardInput(int scanCode) {
        return {((uint64_t)InputSource::Keyboard << 62) | (uint32_t)scanCode};
    }

    inline GenericInput makeGamepadButtonInput(int gamepadIdx, int buttonIndex) {
        return {
            ((uint64_t)InputSource::Gamepad << 62) | ((uint64_t)GamepadInputType::Button << 60)
            | ((uint64_t)(uint32_t)gamepadIdx << 32) | ((uint64_t)(uint32_t)buttonIndex << 8)};
    }

    inline GenericInput makeGamepadAxisInput(int gamepadIdx, int axisIndex, AxisDirection axisDirection) {
        return {
            ((uint64_t)InputSource::Gamepad << 62) | ((uint64_t)GamepadInputType::Axis << 60)
            | ((uint64_t)(uint32_t)gamepadIdx << 32) | ((uint64_t)(uint32_t)axisIndex << 8) | (uint8_t)axisDirection};
    }

    inline GenericInput makeGamepadHatInput(int gamepadIdx, int hatIndex, HatDirection hatDirection) {
        return {
            ((uint64_t)InputSource::Gamepad << 62) | ((uint64_t)GamepadInputType::Hat << 60)
            | ((uint64_t)(uint32_t)gamepadIdx << 32) | ((uint64_t)(uint32_t)hatIndex << 8) | (uint8_t)hatDirection};
    }

    enum class EventType { RecordingStarted, RecordingUpdated, RecordingStopped };

    struct RecordingEvent {
        EventType type;

        union {
            struct {
                Button button;
            } recordingStarted;
            struct {
                Button                              button;
                std::chrono::steady_clock::duration timeSinceStarted;
            } recordingUpdated;
            struct {
                Button button;
            } recordingStopped;
        } data;
    };

    struct InputManager: public Silver::Util::EventEmitter<RecordingEvent> {
        using RecordingStatusCallback = std::function<void(Button, bool)>;

        InputManager() {
            button_state.resize((int)Button::End);
            button_order
                    = {Button::A,
                       Button::B,
                       Button::Start,
                       Button::Select,
                       Button::Up,
                       Button::Down,
                       Button::Left,
                       Button::Right};
        }

        void setRecordingOrder(const std::array<Button, (int)BUTTON_COUNT> &order) {
            DebugCheck(order.size() == 8);
            for(size_t i = 0; i < order.size(); ++i) {
                DebugCheck(order[i] != Button::None);
                button_order[i] = order[i];
            }
        }

        void clear() { std::fill(button_state.begin(), button_state.end(), false); }

        void startRecording(Button button = Button::None) {
            DebugCheck(button != Button::None);
            auto button_idx = getButtonIndex(button);

            if(recording_idx.has_value() && recording_idx.value() == button_idx && start_recording_time.has_value()) {
                return;
            }

            LogInfo("InputManager") << "Started recording for button: " << getButtonName(button);

            startRecordingForIndex(button_idx == -1 ? 0 : button_idx);
            emit(RecordingEvent {.type = EventType::RecordingStarted, .data = {.recordingStarted = {button}}});
        }

        void stopRecording() {
            if(!recording_idx.has_value() && !start_recording_time.has_value()) {
                return;
            }

            LogInfo("InputManager") << "Stopped recording for button: ";

            Button button = button_order[recording_idx.value()];

            recording_idx = std::nullopt;
            start_recording_time.reset();
            emit(RecordingEvent {.type = EventType::RecordingStopped, .data = {.recordingStopped = {button}}});
        }

        bool isRecording() { return recording_idx.has_value(); }

        bool isRecordingForButton(Button button) {
            return recording_idx.has_value() && button_order[recording_idx.value()] == button;
        }

        std::optional<std::chrono::steady_clock::duration> time_since_recording_started() {
            if(!this->isRecording() || !this->start_recording_time.has_value()) {
                return {};
            }

            return {std::chrono::steady_clock::now() - this->start_recording_time.value()};
        }

        void mapButton(GenericInput input, Button button) { input_map[input] = button; }
        void unmapButton(Button button) {
            for(auto it = input_map.begin(); it != input_map.end();) {
                if(it->second == button) {
                    it = input_map.erase(it);
                } else {
                    ++it;
                }
            }
        }

        bool   isInputMapped(GenericInput input) { return input_map.find(input) != input_map.end(); }

        Button getButtonForInput(GenericInput input) {
            if(!input_map.contains(input)) {
                return Button::None;
            }

            return input_map.at(input);
        }

        std::optional<GenericInput> getInputForButton(Button button) {
            for(const auto &node : input_map) {
                if(node.second == button) {
                    return node.first;
                }
            }

            return {};
        }

        std::vector<GenericInput> getInputsForButton(Button button) {
            std::vector<GenericInput> inputs;
            for(const auto &node : input_map) {
                if(node.second == button) {
                    inputs.push_back(node.first);
                }
            }
            return inputs;
        }

        bool sendInput(GenericInput input, bool pressed) {
            Button button = Button::None;
            if(isRecording()) {
                if(!pressed) {
                    return false;
                }

                button = button_order[recording_idx.value()];

                mapButton(input, button);

                auto nextIdx = static_cast<int>(recording_idx.value()) + 1;
                if(nextIdx < button_order.size()) {
                    startRecording(button_order[nextIdx]);
                } else {
                    stopRecording();
                }

                return true;
            }

            if(input.isGamepad()
               && (input.gamepadType() == GamepadInputType::Axis || input.gamepadType() == GamepadInputType::Hat)) {
                GenericInput base = input.getBase();
                for(auto const &[mapped_input, mapped_button] : input_map) {
                    if(mapped_input.getBase().id == base.id) {
                        button_state[(int)mapped_button] = false;
                    }
                }
            }

            button = getButtonForInput(input);
            if(button != Button::None) {
                button_state[(int)button] = pressed;
                return true;
            }

            return false;
        }

        Button getRecordingButton() { return isRecording() ? button_order[recording_idx.value()] : Button::None; }

        bool   eraseRecordingButton() {
            if(!isRecording()) {
                return false;
            }

            Button button = button_order[recording_idx.value()];

            unmapButton(button);
            stopRecording();
            return true;
        }

        bool isButtonPressed(Button button) { return button_state[(int)button]; }

        void getButtonStates(Silver::JoypadState &button_states) {
            button_states.a      = isButtonPressed(Button::A);
            button_states.b      = isButtonPressed(Button::B);
            button_states.start  = isButtonPressed(Button::Start);
            button_states.select = isButtonPressed(Button::Select);
            button_states.up     = isButtonPressed(Button::Up);
            button_states.down   = isButtonPressed(Button::Down);
            button_states.left   = isButtonPressed(Button::Left);
            button_states.right  = isButtonPressed(Button::Right);
            button_states.l      = false;
            button_states.r      = false;
        }

    private:
        int getButtonIndex(Button button) {
            for(size_t i = 0; i < button_order.size(); ++i) {
                if(button_order[i] == button) {
                    return static_cast<int>(i);
                }
            }

            return -1;
        }

        void startRecordingForIndex(int button_idx) {
            DebugCheck(button_idx >= 0 && button_idx < button_order.size());

            recording_idx        = std::optional<int>(button_idx);
            start_recording_time = std::chrono::steady_clock::now();
        }

        std::unordered_map<GenericInput, Button>             input_map {};
        std::vector<bool>                                    button_state {};
        std::vector<Button>                                  button_order {};
        std::optional<int>                                   recording_idx = std::nullopt;
        std::optional<std::chrono::steady_clock::time_point> start_recording_time;
    };
} // namespace Silver::Input
