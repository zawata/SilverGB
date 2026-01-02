#pragma once

#include <array>
#include <functional>
#include <optional>
#include <wx/panel.h>
#include <wx/textctrl.h>

#include "../models/settings_model.hpp"
#include "wx/graphics.h"

namespace Silver::Widgets {
    /// Visual GameBoy button layout widget for input configuration
    /// Displays buttons in Game Boy layout: D-pad, A/B buttons, Start/Select
    class GameBoyInputWidget: public wxPanel {
    public:
        explicit GameBoyInputWidget(wxWindow *parent, wxWindowID id = wxID_ANY);
        ~GameBoyInputWidget() override = default;

        /// Button selection callback: called when a button is clicked
        using ButtonCallback           = std::function<void(Models::EmulatorButton)>;
        void setButtonCallback(ButtonCallback callback);

        /// Set which button is currently in "edit mode" (highlighted)
        void setSelectedButton(std::optional<Models::EmulatorButton> button);
        [[nodiscard]] std::optional<Models::EmulatorButton> getSelectedButton() const { return selectedButton_; }

        /// Update button label text (shows current key binding)
        void                   setButtonLabel(Models::EmulatorButton button, const wxString &label);
        [[nodiscard]] wxString getButtonLabel(Models::EmulatorButton button) const;

        /// Set which buttons are currently pressed (for visual feedback)
        void                   setButtonPressed(Models::EmulatorButton button, bool pressed);

        // UI Colors
        static const wxColour  COLOR_PRESSED;
        static const wxColour  COLOR_SELECTED;
        static const wxColour  COLOR_HOVERED;
        static const wxColour  COLOR_ACTION_BUTTON;
        static const wxColour  COLOR_DPAD;
        static const wxColour  COLOR_OUTLINE;
        static const wxColour  COLOR_TEXT;
        static const wxColour  COLOR_BACKGROUND;

    private:
        void                                                onPaint(wxPaintEvent &event);
        void                                                onMouseClick(wxMouseEvent &event);
        void                                                onMouseMove(wxMouseEvent &event);

        /// Get button at screen position (returns nullopt if no button hit)
        [[nodiscard]] std::optional<Models::EmulatorButton> getButtonAt(const wxPoint &pos) const;

        bool                                                isButtonSelected(Models::EmulatorButton btn);
        bool                                                isButtonHovered(Models::EmulatorButton btn);
        bool                                                isButtonPressed(Models::EmulatorButton btn);

        /// Button layout data
        struct ButtonLayout {
            wxGraphicsMatrix transform;
        };

        wxGraphicsPath                        m_dpadPath;
        wxGraphicsPath                        m_circlePath;
        wxGraphicsPath                        m_pillPath;

        std::array<ButtonLayout, 8>           buttonLayouts_;
        std::array<wxString, 8>               buttonLabels_;
        // std::array<wxTextCtrl *, 8>           buttonTextCtrls_;
        std::array<bool, 8>                   buttonPressed_;
        std::optional<Models::EmulatorButton> selectedButton_;
        std::optional<Models::EmulatorButton> hoveredButton_;
        ButtonCallback                        callback_;

        /// Layout constants
        static constexpr int                  WIDGET_WIDTH       = 500;
        static constexpr int                  WIDGET_HEIGHT      = 300;
        static constexpr int                  DPAD_ARM_WIDTH     = 30;
        static constexpr int                  DPAD_ARM_HEIGHT    = 45;
        static constexpr int                  ACTION_BUTTON_SIZE = 45;
        static constexpr int                  PILL_WIDTH         = 50;
        static constexpr int                  PILL_HEIGHT        = 25;
        static constexpr int                  TEXT_WIDTH         = 100;
        static constexpr int                  TEXT_HEIGHT        = 25;
        static constexpr int                  BUTTON_ROTATION    = 25;

        void                                  calculateLayout();
    };

} // namespace Silver::Widgets
