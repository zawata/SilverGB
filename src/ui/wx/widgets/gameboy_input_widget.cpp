#include "gameboy_input_widget.hpp"

#include <memory>
#include <utility>
#include <wx/dcbuffer.h>
#include <wx/graphics.h>

namespace {
    using Button                                 = Silver::Input::Button;
    // Map internal index (0-7) to Input::Button
    // Order MUST match the widget's internal logic: 0-3 DPad, 4-5 A/B, 6-7 Start/Select
    constexpr std::array<Button, 8> BUTTON_ORDER = {
        Button::Up, Button::Down, Button::Left, Button::Right, Button::A, Button::B, Button::Start, Button::Select};

    int getButtonIndex(Button btn) {
        for(size_t i = 0; i < BUTTON_ORDER.size(); ++i) {
            if(BUTTON_ORDER[i] == btn) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }
}

namespace Silver::Widgets {

    const wxColour GameBoyInputWidget::COLOR_PRESSED       = wxColour(255, 200, 0);
    const wxColour GameBoyInputWidget::COLOR_SELECTED      = wxColour(100, 150, 255);
    const wxColour GameBoyInputWidget::COLOR_HOVERED       = wxColour(220, 220, 220);
    const wxColour GameBoyInputWidget::COLOR_ACTION_BUTTON = wxColour(190, 30, 30);
    const wxColour GameBoyInputWidget::COLOR_DPAD          = wxColour(60, 60, 60);
    const wxColour GameBoyInputWidget::COLOR_OUTLINE       = wxColour(30, 30, 30);
    const wxColour GameBoyInputWidget::COLOR_TEXT          = wxColour(70, 70, 70);
    const wxColour GameBoyInputWidget::COLOR_BACKGROUND    = wxColour(240, 240, 245);

    GameBoyInputWidget::GameBoyInputWidget(wxWindow *parent, wxWindowID id) :
        wxPanel(parent, id, wxDefaultPosition, wxSize(WIDGET_WIDTH, WIDGET_HEIGHT)),
        buttonLabels_({"Up", "Down", "Left", "Right", "A", "B", "START", "SELECT"}),
        buttonPressed_({false, false, false, false, false, false, false, false}),
        selectedButton_(std::nullopt),
        hoveredButton_(std::nullopt),
        callback_(nullptr) {

        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(COLOR_BACKGROUND);

        // Initialize Master Paths once to reuse across all frames
        wxMemoryDC                         dc;
        std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
        if(gc) {
            m_dpadPath = gc->CreatePath();
            m_dpadPath.MoveToPoint(0, 0);
            m_dpadPath.AddLineToPoint(-DPAD_ARM_WIDTH / 2.0, -DPAD_ARM_WIDTH / 2.0);
            m_dpadPath.AddLineToPoint(-DPAD_ARM_WIDTH / 2.0, -DPAD_ARM_HEIGHT);
            m_dpadPath.AddLineToPoint(DPAD_ARM_WIDTH / 2.0, -DPAD_ARM_HEIGHT);
            m_dpadPath.AddLineToPoint(DPAD_ARM_WIDTH / 2.0, -DPAD_ARM_WIDTH / 2.0);
            m_dpadPath.CloseSubpath();

            m_circlePath = gc->CreatePath();
            m_circlePath.AddCircle(0, 0, ACTION_BUTTON_SIZE / 2.0);

            m_pillPath = gc->CreatePath();
            m_pillPath.AddRoundedRectangle(
                    -PILL_WIDTH / 2.0, -PILL_HEIGHT / 2.0, PILL_WIDTH, PILL_HEIGHT, PILL_HEIGHT / 2.0);
        }

        // Bind Resize Event to recalculate percentages
        Bind(wxEVT_SIZE, [this](wxSizeEvent &e) {
            calculateLayout();
            e.Skip();
        });

        calculateLayout();

        Bind(wxEVT_PAINT, &GameBoyInputWidget::onPaint, this);
        Bind(wxEVT_LEFT_DOWN, &GameBoyInputWidget::onMouseClick, this);
        Bind(wxEVT_MOTION, &GameBoyInputWidget::onMouseMove, this);
    }

    void GameBoyInputWidget::calculateLayout() {
        wxSize sz = GetClientSize();
        if(sz.x <= 0 || sz.y <= 0) {
            return;
        }

        wxMemoryDC                         dc;
        std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
        auto                               setupBtn = [&](Input::Button btn, double x, double y, double angle) {
            int idx = getButtonIndex(btn);
            if(idx < 0) {
                return;
            }

            wxGraphicsMatrix m = gc->CreateMatrix();
            m.Translate(x, y);
            m.Rotate(angle * M_PI / 180.0);
            buttonLayouts_[idx].transform = m;
        };

        // 1. D-Pad: 22% inset from left, vertically centered
        double dpadX = sz.x * 0.22;
        double dpadY = sz.y * 0.50;
        setupBtn(Input::Button::Up, dpadX, dpadY, 0);
        setupBtn(Input::Button::Right, dpadX, dpadY, 90);
        setupBtn(Input::Button::Down, dpadX, dpadY, 180);
        setupBtn(Input::Button::Left, dpadX, dpadY, 270);

        // 2. A/B Buttons: 22% inset from right, vertically aligned with D-Pad
        // A is higher/right, B is lower/left relative to their local group center
        double abCenterX = sz.x * (1.0 - 0.22);
        double abCenterY = dpadY;
        setupBtn(Input::Button::B, abCenterX - 25, abCenterY + 15, -BUTTON_ROTATION);
        setupBtn(Input::Button::A, abCenterX + 25, abCenterY - 15, -BUTTON_ROTATION);

        // 3. Start/Select: Horizontally centered, 30% from bottom
        double ssX = sz.x * 0.50;
        double ssY = sz.y * (1.0 - 0.30);
        setupBtn(Input::Button::Select, ssX - 35, ssY, -BUTTON_ROTATION);
        setupBtn(Input::Button::Start, ssX + 35, ssY, -BUTTON_ROTATION);

        Refresh();
    }

    void GameBoyInputWidget::onPaint(wxPaintEvent &) {
        wxBufferedPaintDC dc(this);
        dc.Clear();

        std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
        if(!gc) {
            return;
        }

        wxFont labelFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD);
        gc->SetFont(labelFont, COLOR_TEXT);

        for(int i = 0; i < 8; ++i) {
            Input::Button btn = BUTTON_ORDER[i];

            wxColour      col = isButtonPressed(btn)  ? COLOR_PRESSED
                              : isButtonSelected(btn) ? COLOR_SELECTED
                              : isButtonHovered(btn)  ? COLOR_HOVERED
                                                      : (i >= 4 && i <= 5 ? COLOR_ACTION_BUTTON : COLOR_DPAD);

            gc->PushState();
            gc->SetTransform(buttonLayouts_[i].transform);
            gc->SetBrush(wxBrush(col));
            gc->SetPen(wxPen(COLOR_OUTLINE, 2));

            if(i < 4) {
                gc->FillPath(m_dpadPath);
                gc->StrokePath(m_dpadPath);
            } else if(i < 6) {
                gc->FillPath(m_circlePath);
                gc->StrokePath(m_circlePath);
            } else {
                gc->FillPath(m_pillPath);
                gc->StrokePath(m_pillPath);
            }
            gc->PopState();
        }
    }

    std::optional<Input::Button> GameBoyInputWidget::getButtonAt(const wxPoint &pos) const {
        // We need a context to perform matrix inversions
        wxMemoryDC                         dc;
        std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));

        for(int i = 0; i < 8; ++i) {
            wxGraphicsMatrix inv = buttonLayouts_[i].transform;
            inv.Invert();

            double lx = pos.x;
            double ly = pos.y;
            inv.TransformPoint(&lx, &ly);

            bool hit = false;
            if(i < 4) {
                hit = m_dpadPath.Contains(lx, ly);
            } else if(i < 6) {
                hit = m_circlePath.Contains(lx, ly);
            } else {
                hit = m_pillPath.Contains(lx, ly);
            }

            if(hit) {
                return BUTTON_ORDER[i];
            }
        }
        return std::nullopt;
    }

    void GameBoyInputWidget::onMouseClick(wxMouseEvent &event) {
        auto button = getButtonAt(event.GetPosition());
        if(button) {
            // selectedButton_ = button; // Removed: Let Presenter handle state change
            if(callback_) {
                callback_(button.value());
            }
            Refresh();
        }
    }

    void GameBoyInputWidget::onMouseMove(wxMouseEvent &event) {
        auto button = getButtonAt(event.GetPosition());
        if(button != hoveredButton_) {
            hoveredButton_ = button;
            SetCursor(button ? wxCursor(wxCURSOR_HAND) : wxCursor(wxCURSOR_ARROW));
            Refresh();
        }
    }

    bool GameBoyInputWidget::isButtonSelected(Input::Button btn) {
        return selectedButton_.has_value() && selectedButton_.value() == btn;
    }

    bool GameBoyInputWidget::isButtonHovered(Input::Button btn) {
        return hoveredButton_.has_value() && hoveredButton_.value() == btn;
    }

    bool GameBoyInputWidget::isButtonPressed(Input::Button btn) {
        int idx = getButtonIndex(btn);
        if(idx >= 0 && idx < 8) {
            return buttonPressed_[idx];
        }
        return false;
    }

    void GameBoyInputWidget::setButtonCallback(ButtonCallback callback) { callback_ = std::move(callback); }

    void GameBoyInputWidget::setSelectedButton(std::optional<Input::Button> button) {
        selectedButton_ = button;
        Refresh();
    }

    void GameBoyInputWidget::setButtonLabel(Input::Button button, const wxString &label) {
        int idx = getButtonIndex(button);
        if(idx >= 0 && idx < 8) {
            buttonLabels_[idx] = label;
            Refresh();
        }
    }

    wxString GameBoyInputWidget::getButtonLabel(Input::Button button) const {
        int idx = getButtonIndex(button);
        if(idx >= 0 && idx < 8) {
            return buttonLabels_[idx];
        }
        return "";
    }

    void GameBoyInputWidget::setButtonPressed(Input::Button button, bool pressed) {
        int idx = getButtonIndex(button);
        if(idx >= 0 && idx < 8) {
            buttonPressed_[idx] = pressed;
            Refresh();
        }
    }

} // namespace Silver::Widgets