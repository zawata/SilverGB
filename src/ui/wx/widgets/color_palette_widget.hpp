#pragma once

#include <array>
#include <wx/colour.h>
#include <wx/panel.h>

#include "../models/settings_model.hpp"

namespace Silver::Widgets {

    class ColorPaletteWidget: public wxPanel {
    public:
        explicit ColorPaletteWidget(wxWindow *parent, wxWindowID id = wxID_ANY);
        ~ColorPaletteWidget() override = default;

        void                         setPalette(const std::array<Models::Color, 4> &palette);
        [[nodiscard]] std::array<Models::Color, 4> getPalette() const;

        void                         setEditable(bool editable);
        [[nodiscard]] bool                         isEditable() const { return editable_; }

    private:
        void                         onPaint(wxPaintEvent &event);
        void                         onMouseClick(wxMouseEvent &event);

        [[nodiscard]] static int     getColorIndexAt(const wxPoint &pos);
        void                         openColorPicker(int index);

        std::array<Models::Color, 4> palette_;
        bool                         editable_;

        static constexpr int         COLOR_BOX_WIDTH  = 15;
        static constexpr int         COLOR_BOX_HEIGHT = 15;
        static constexpr int         SPACING          = 5;
    };

} // namespace Silver::Widgets
