#pragma once

// Prevent wxWidgets from including system GL headers

#include <memory>

// NOLINTNEXTLINE(bugprone-reserved-identifier) — name matches wx internal guard.
#define __WXGLCANVAS_H_BASE__

#include <wx/glcanvas.h>
#include <wx/wx.h>

#include "util/types/pixel.hpp"

#include "placement_strategies.hpp"

namespace Silver::Views {

    /// Emulator display view - passive component for rendering frame buffer
    /// Follows MVP pattern: only presentation logic, no business logic
    class EmulatorView: public wxGLCanvas {
    public:
        EmulatorView(wxWindow *parent, wxSize const &core_size);
        ~EmulatorView() override;

        void updateFrame(const uint8_t *pixels, size_t length);
        void clear();

        // Reconfigure the canvas for a different core native resolution
        // (e.g. GB 160x144 → GBA 240x160). Idempotent.
        void setCoreSize(wxSize const &core_size);

        void setPlacementStrategy(std::unique_ptr<IPlacementStrategy> strategy);

    private:
        void                                onPaint(wxPaintEvent &event);
        void                                onSize(wxSizeEvent &event);
        void                                initGL();
        void                                renderFrame();

        std::unique_ptr<IPlacementStrategy> mPlacementStrategy;

        wxSize                              mCoreSize;
        std::vector<Silver::Pixel>          frameBuffer_;
        std::vector<uint8_t>                encodedBuffer_;
        bool                                hasData_;

        wxGLContext                        *glContext_;
        bool                                glInitialized_;

        // OpenGL resources
        unsigned int                        textureId_;
    };

} // namespace Silver::Views
