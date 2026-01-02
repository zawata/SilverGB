#pragma once

// Prevent wxWidgets from including system GL headers
#define __WXGLCANVAS_H_BASE__

#include <cstdint>
#include <vector>
#include <wx/glcanvas.h>
#include <wx/wx.h>

namespace Silver::Views {

    /// Emulator display view - passive component for rendering frame buffer
    /// Follows MVP pattern: only presentation logic, no business logic
    class EmulatorView: public wxFrame {
    public:
        EmulatorView(wxWindow *parent, uint32_t width, uint32_t height);
        virtual ~EmulatorView();

        void updateFrame(const uint8_t *pixels, size_t length);
        void setScale(float scale);
        void clear();

    private:
        void                 onPaint(wxPaintEvent &event);
        void                 onSize(wxSizeEvent &event);
        void                 initGL();
        void                 renderFrame();

        wxGLCanvas          *canvas_;

        uint32_t             width_;
        uint32_t             height_;
        float                scale_;
        std::vector<uint8_t> frameBuffer_;
        bool                 hasData_;

        wxGLContext         *glContext_;
        bool                 glInitialized_;

        // OpenGL resources
        unsigned int         textureId_;
    };

} // namespace Silver::Views
