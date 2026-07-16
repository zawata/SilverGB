#include "emulator_view.hpp"

namespace {
#if wxCHECK_VERSION(3, 1, 0)
    wxGLAttributes getGLAttributes() {
        wxGLAttributes attributes;
        attributes.PlatformDefaults().BufferSize(24).MinRGBA(8, 8, 8, 0).Depth(24).Stencil(0).DoubleBuffer().EndList();
        return attributes;
    }
#else
#error "C++20 is required for this project."
#endif
}

namespace Silver::Views {

    EmulatorView::EmulatorView(wxWindow *parent, wxSize const &core_size) :
#if wxCHECK_VERSION(3, 1, 0)
        wxGLCanvas(parent, getGLAttributes()),
#else
        wxGLCanvas(parent, wxID_ANY, getGLAttribList()),
#endif
        mCoreSize(core_size),
        frameBuffer_(core_size.x * core_size.y),
        encodedBuffer_(core_size.x * core_size.y * 4),
        hasData_(false),
        glContext_(new wxGLContext(this)),
        glInitialized_(false),
        textureId_(0) {

        mPlacementStrategy = std::make_unique<FitCenterStrategy>();

        Bind(wxEVT_PAINT, &EmulatorView::onPaint, this);
        Bind(wxEVT_SIZE, &EmulatorView::onSize, this);
    }

    EmulatorView::~EmulatorView() {
        if(glContext_) {
            SetCurrent(*glContext_);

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

        SetCurrent(*glContext_);

        glInitialized_ = true;

        // Create texture
        glGenTextures(1, &textureId_);
        glBindTexture(GL_TEXTURE_2D, textureId_);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, (GLint)GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, (GLint)GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, (GLint)GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, (GLint)GL_NEAREST);

        // Allocate texture storage
        glTexImage2D(GL_TEXTURE_2D, 0, (GLint)GL_RGBA, mCoreSize.x, mCoreSize.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    }

    void EmulatorView::updateFrame(const uint8_t *pixels, size_t length) {
        if(length != mCoreSize.x * mCoreSize.y * 4) {
            wxLogWarning("Frame buffer size mismatch. Expected %u, got %zu", mCoreSize.x * mCoreSize.y * 4, length);
            return;
        }

        const auto *pixelData = reinterpret_cast<const Silver::Pixel *>(pixels);
        std::copy(pixelData, pixelData + (length / 4), frameBuffer_.begin());
        hasData_ = true;

        Refresh(false);
    }

    void EmulatorView::clear() {
        std::fill(frameBuffer_.begin(), frameBuffer_.end(), Silver::Pixel {});
        hasData_ = false;
        Refresh(false);
    }

    void EmulatorView::setCoreSize(wxSize const &core_size) {
        if(core_size == mCoreSize) {
            return;
        }

        mCoreSize = core_size;
        frameBuffer_.assign(core_size.x * core_size.y, Silver::Pixel {});
        encodedBuffer_.assign(core_size.x * core_size.y * 4, 0);
        hasData_ = false;

        if(glInitialized_ && glContext_) {
            SetCurrent(*glContext_);
            glBindTexture(GL_TEXTURE_2D, textureId_);
            glTexImage2D(
                    GL_TEXTURE_2D, 0, (GLint)GL_RGBA, mCoreSize.x, mCoreSize.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        }

        Refresh(false);
    }

    void EmulatorView::onPaint(wxPaintEvent &event) {
        wxPaintDC dc(this);

        if(!glContext_) {
            return;
        }

        SetCurrent(*glContext_);

        if(!glInitialized_) {
            initGL();
        }

        renderFrame();
    }

    void EmulatorView::onSize(wxSizeEvent &event) {
        if(!glContext_) {
            return;
        }

        SetCurrent(*glContext_);

        wxSize       size        = GetClientSize();
        const double scaleFactor = GetContentScaleFactor();
        glViewport(0, 0, (GLint)(size.GetWidth() * scaleFactor), (GLint)(size.GetHeight() * scaleFactor));

        Refresh(false);
    }

    void EmulatorView::setPlacementStrategy(std::unique_ptr<IPlacementStrategy> strategy) {
        if(strategy) {
            mPlacementStrategy = std::move(strategy);
            Refresh(false);
        }
    }

    void EmulatorView::renderFrame() {
        // Explicitly reset matrices and state for 2D rendering
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        glDisable(GL_DEPTH_TEST);
        glDisable(GL_LIGHTING);
        glEnable(GL_TEXTURE_2D);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

        // Clear screen
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        if(!hasData_) {
            SwapBuffers();
            return;
        }

        // Encode pixels to byte stream for OpenGL
        if(encodedBuffer_.size() != frameBuffer_.size() * 4) {
            encodedBuffer_.resize(frameBuffer_.size() * 4);
        }

        Silver::PixelBufferEncoder<uint8_t>::encodePixelBuffer<Silver::PixelFormat::RGBA>(
                encodedBuffer_.data(), encodedBuffer_.size(), frameBuffer_);

        // Update texture with frame buffer data
        glBindTexture(GL_TEXTURE_2D, textureId_);
        glTexSubImage2D(
                GL_TEXTURE_2D, 0, 0, 0, mCoreSize.x, mCoreSize.y, GL_RGBA, GL_UNSIGNED_BYTE, encodedBuffer_.data());

        std::array<Point<double>, 4> corners{};
        if(mPlacementStrategy) {
            corners = mPlacementStrategy->calcQuadCorners(
                    {static_cast<double>(GetClientSize().GetWidth()), static_cast<double>(GetClientSize().GetHeight())},
                    {static_cast<double>(mCoreSize.x), static_cast<double>(mCoreSize.y)});
        } else {
            FitCenterStrategy fallback;
            corners = fallback.calcQuadCorners(
                    {static_cast<double>(GetClientSize().GetWidth()), static_cast<double>(GetClientSize().GetHeight())},
                    {static_cast<double>(mCoreSize.x), static_cast<double>(mCoreSize.y)});
        }

        // Draw a textured quad
        glBegin(GL_TRIANGLE_STRIP);
        glTexCoord2f(0.0f, 0.0f);
        glVertex2f((float)corners[0].x, (float)corners[0].y);
        glTexCoord2f(1.0f, 0.0f);
        glVertex2f((float)corners[1].x, (float)corners[1].y);
        glTexCoord2f(0.0f, 1.0f);
        glVertex2f((float)corners[2].x, (float)corners[2].y);
        glTexCoord2f(1.0f, 1.0f);
        glVertex2f((float)corners[3].x, (float)corners[3].y);
        glEnd();

        SwapBuffers();
    }

} // namespace Silver::Views
