#include "manager.hpp"

#include <sstream>

const char *buttonStr[] = {"None", "A", "B", "Start", "Select", "Up", "Down", "Left", "Right"};

const char *Silver::Input::getButtonName(Button button) {
    if(button >= Button::_End) {
        button = Button::None;
    }

    return buttonStr[(int)button];
}

const char *hatDirectionStr[]
        = {"Center", "North", "North East", "East", "South East", "South", "South West", "West", "North West"};

const char *Silver::Input::getHatDirectionName(Silver::Input::HatDirection direction) {
    if(direction >= Silver::Input::HatDirection::_End) {
        return "invalid";
    }

    return hatDirectionStr[(int)direction];
}

const char *axisDirectionStr[] = {"Center", "Positive", "Negative"};

const char *Silver::Input::getAxisDirectionName(Silver::Input::AxisDirection direction) {
    if(direction >= Silver::Input::AxisDirection::_End) {
        return "invalid";
    }

    return axisDirectionStr[(int)direction];
}

std::string Silver::Input::getInputDescription(const GenericInput &action) {
    std::stringstream ss;
    if(action.isKeyboard()) {
        ss << "Keyboard " << action.inputIdx();
    } else if(action.isGamepad()) {
        ss << "Gamepad " << action.deviceIdx() << " ";
        auto type = action.gamepadType();
        switch(type) {
        case GamepadInputType::Axis:
            ss << "Axis " << action.inputIdx() << " "
               << getAxisDirectionName(static_cast<AxisDirection>(action.direction()));
            break;
        case GamepadInputType::Button:
            ss << "Button " << action.inputIdx();
            break;
        case GamepadInputType::Hat:
            ss << "Hat " << action.inputIdx() << " "
               << getHatDirectionName(static_cast<HatDirection>(action.direction()));
            break;
        }
    } else {
        ss << "None";
    }

    return ss.str();
}
