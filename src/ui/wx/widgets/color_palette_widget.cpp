#include "color_palette_widget.hpp"

#include <wx/colordlg.h>
#include <wx/dcbuffer.h>

namespace Silver::Widgets {

    ColorPaletteWidget::ColorPaletteWidget(wxWindow *parent, wxWindowID id) :
        wxPanel(parent, id, wxDefaultPosition,
                wxSize(COLOR_BOX_WIDTH + 2 * SPACING, 4 * COLOR_BOX_HEIGHT + 4 * SPACING)),
        palette_({
            Models::Color {0, 0, 0},
             Models::Color {0, 0, 0},
             Models::Color {0, 0, 0},
             Models::Color {0, 0, 0}
    }),
        editable_(false) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);

        Bind(wxEVT_PAINT, &ColorPaletteWidget::onPaint, this);
        Bind(wxEVT_LEFT_DOWN, &ColorPaletteWidget::onMouseClick, this);
    }

    void ColorPaletteWidget::setPalette(const std::array<Models::Color, 4> &palette) {
        palette_ = palette;
        Refresh();
    }

    std::array<Models::Color, 4> ColorPaletteWidget::getPalette() const { return palette_; }

    void                         ColorPaletteWidget::setEditable(bool editable) {
        editable_ = editable;
        SetCursor(editable ? wxCursor(wxCURSOR_HAND) : wxCursor(wxCURSOR_ARROW));
    }

    void ColorPaletteWidget::onPaint(wxPaintEvent &event) {
        wxBufferedPaintDC dc(this);
        dc.Clear();

        for(int i = 0; i < 4; i++) {
            int         x     = SPACING;
            int         y     = SPACING + i * (COLOR_BOX_WIDTH + SPACING);

            const auto &color = palette_[i];
            wxColour    wxColor(color.r, color.g, color.b);

            dc.SetBrush(wxBrush(wxColor));
            dc.SetPen(wxPen(*wxBLACK, 2));
            dc.DrawRectangle(x, y, COLOR_BOX_WIDTH, COLOR_BOX_HEIGHT);
        }
    }

    void ColorPaletteWidget::onMouseClick(wxMouseEvent &event) {
        if(!editable_) {
            return;
        }

        int index = getColorIndexAt(event.GetPosition());
        if(index >= 0 && index < 4) {
            openColorPicker(index);
        }
    }

    int ColorPaletteWidget::getColorIndexAt(const wxPoint &pos) const {
        for(int i = 0; i < 4; i++) {
            int    x = SPACING + i * (COLOR_BOX_WIDTH + SPACING);
            int    y = SPACING;

            wxRect rect(x, y, COLOR_BOX_WIDTH, COLOR_BOX_HEIGHT);
            if(rect.Contains(pos)) {
                return i;
            }
        }
        return -1;
    }

    void ColorPaletteWidget::openColorPicker(int index) {
        const auto  &color = palette_[index];
        wxColour     initialColor(color.r, color.g, color.b);

        wxColourData colorData;
        colorData.SetColour(initialColor);

        wxColourDialog dialog(this, &colorData);
        if(dialog.ShowModal() == wxID_OK) {
            wxColour selectedColor = dialog.GetColourData().GetColour();
            palette_[index]        = Models::Color {selectedColor.Red(), selectedColor.Green(), selectedColor.Blue()};
            Refresh();
        }
    }

} // namespace Silver::Widgets
