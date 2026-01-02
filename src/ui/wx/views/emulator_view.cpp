
#include "emulator_view.hpp"

inline wxGLCanvas *init_wxGLCanvas(wxWindow *parent) {
    // TODO: I'm not sure about how required most of these options are.
#if wxCHECK_VERSION(3, 1, 0)
    wxGLAttributes attributes;
    attributes.PlatformDefaults().BufferSize(24).MinRGBA(8, 8, 8, 0).Depth(24).Stencil(0).DoubleBuffer().EndList();
    return new wxGLCanvas {parent, attributes};
#else
    int attrib_list[] = {
        WX_GL_BUFFER_SIZE,
        24,
        WX_GL_MIN_RED,
        8,
        WX_GL_MIN_GREEN,
        8,
        WX_GL_MIN_BLUE,
        8,
        WX_GL_MIN_ALPHA,
        0,
        WX_GL_DEPTH_SIZE,
        24,
        WX_GL_STENCIL_SIZE,
        0,
        WX_GL_DOUBLEBUFFER,
        0 // terminate the list
    };

    return new wxGLCanvas {parent, wxID_ANY, attrib_list};
#endif
}

namespace Silver::Views {

    EmulatorView::EmulatorView(wxWindow *parent, uint32_t width, uint32_t height) :
        wxFrame(nullptr, wxID_ANY, "Emulator View"),
        canvas_(init_wxGLCanvas(this)),
        glContext_(new wxGLContext {canvas_}),
        width_(width),
        height_(height),
        scale_(2.0f),
        frameBuffer_(width * height * 4, 0),
        hasData_(false),
        glInitialized_(false),
        textureId_(0) {

        auto *bSizer = new wxBoxSizer {wxVERTICAL};
        bSizer->Add(canvas_, 1, wxALL | wxEXPAND);
        SetSizer(bSizer);
        Layout();
        bSizer->Fit(this);

        Bind(wxEVT_PAINT, &EmulatorView::onPaint, this);
        Bind(wxEVT_SIZE, &EmulatorView::onSize, this);
    }

    EmulatorView::~EmulatorView() {
        if(glContext_) {
            canvas_->SetCurrent(*glContext_);

            if(textureId_) {
                glDeleteTextures(1, &textureId_);
            }

            delete glContext_;
        }
    }

    void EmulatorView::initGL() {
        if(glInitialized_) {
            return;
        }

        canvas_->SetCurrent(*glContext_);

        glInitialized_ = true;

        // Create texture
        glGenTextures(1, &textureId_);
        glBindTexture(GL_TEXTURE_2D, textureId_);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, (GLint)GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, (GLint)GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, (GLint)GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, (GLint)GL_NEAREST);

        // Allocate texture storage
        glTexImage2D(GL_TEXTURE_2D, 0, (GLint)GL_RGBA, width_, height_, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    }

    void EmulatorView::updateFrame(const uint8_t *pixels, size_t length) {
        if(length != width_ * height_ * 4) {
            wxLogWarning("Frame buffer size mismatch. Expected %u, got %zu", width_ * height_ * 4, length);
            return;
        }

        std::copy(pixels, pixels + length, frameBuffer_.begin());
        hasData_ = true;

        Refresh(false);
    }

    void EmulatorView::setScale(float scale) {
        if(scale < 1.0f || scale > 4.0f) {
            wxLogWarning("Scale must be between 1.0 and 4.0");
            return;
        }

        scale_ = scale;
        SetSize(static_cast<int>(width_ * scale), static_cast<int>(height_ * scale));
    }

    void EmulatorView::clear() {
        std::fill(frameBuffer_.begin(), frameBuffer_.end(), 0);
        hasData_ = false;
        Refresh(false);
    }

    void EmulatorView::onPaint(wxPaintEvent &event) {
        wxPaintDC dc(this);

        if(!glContext_) {
            return;
        }

        canvas_->SetCurrent(*glContext_);

        if(!glInitialized_) {
            initGL();
        }

        renderFrame();
    }

    void EmulatorView::onSize(wxSizeEvent &event) {
        if(!glContext_) {
            return;
        }

        canvas_->SetCurrent(*glContext_);

        wxSize size = GetSize();
        glViewport(0, 0, size.GetWidth(), size.GetHeight());

        Refresh(false);
    }

    void EmulatorView::renderFrame() {
        // Clear screen
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        if(!hasData_) {
            canvas_->SwapBuffers();
            return;
        }

        // Update texture with frame buffer data
        glBindTexture(GL_TEXTURE_2D, textureId_);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width_, height_, GL_RGBA, GL_UNSIGNED_BYTE, frameBuffer_.data());

        // Use fixed-function pipeline
        glEnable(GL_TEXTURE_2D);

        // Draw a textured quad
        glBegin(GL_TRIANGLE_STRIP);
        glTexCoord2f(0.0f, 0.0f);
        glVertex2f(-1.0f, 1.0f);
        glTexCoord2f(0.0f, 1.0f);
        glVertex2f(-1.0f, -1.0f);
        glTexCoord2f(1.0f, 0.0f);
        glVertex2f(1.0f, 1.0f);
        glTexCoord2f(1.0f, 1.0f);
        glVertex2f(1.0f, -1.0f);
        glEnd();

        glDisable(GL_TEXTURE_2D);

        canvas_->SwapBuffers();
    }

} // namespace Silver::Views
