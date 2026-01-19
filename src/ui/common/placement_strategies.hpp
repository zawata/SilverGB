#pragma once

#include <algorithm>
#include <array>

namespace Silver::Views {

    template<typename T>
    struct Point {
        static_assert(std::is_arithmetic_v<T>, "Point can only be instantiated with arithmetic types");

        T x, y;
    };

    template<typename T>
    struct Size {
        static_assert(std::is_arithmetic_v<T>, "Size can only be instantiated with arithmetic types");

        T width, height;
    };

    /**
     * @brief Strategy interface for determining how a content rectangle (core)
     * is mapped to a window in Normalized Device Coordinates (-1.0 to 1.0).
     */
    struct IPlacementStrategy {
        virtual ~IPlacementStrategy() = default;

        /**
         * @return std::array ordered as: [0]Top-Left, [1]Top-Right, [2]Bottom-Left, [3]Bottom-Right
         */
        [[nodiscard]] virtual std::array<Point<double>, 4>
        calcQuadCorners(Size<double> const &win_bounds, Size<double> const &core_size) const = 0;
    };

    /**
     * @brief "Letterbox/Pillarbox" - Fits content entirely within bounds
     * while maintaining aspect ratio and centering it.
     */
    struct FitCenterStrategy: public IPlacementStrategy {
        [[nodiscard]] std::array<Point<double>, 4>
        calcQuadCorners(Size<double> const &win, Size<double> const &core) const override {
            double const scale      = std::min(win.width / core.width, win.height / core.height);

            double const ndc_half_w = (core.width * scale) / win.width; // Simplified: (core * scale) * (2.0 / win) * 0.5
            double const ndc_half_h = (core.height * scale) / win.height;

            return {
                {{-ndc_half_w, ndc_half_h},
                 {ndc_half_w, ndc_half_h},
                 {-ndc_half_w, -ndc_half_h},
                 {ndc_half_w, -ndc_half_h}}
            };
        }
    };

    /**
     * @brief "Fixed Scale" - Renders core at a specific multiplier, centered.
     * A scale of 1.0 renders the core at its native pixel size.
     */
    class FixedScaleStrategy: public IPlacementStrategy {
        double scale;

    public:
        explicit FixedScaleStrategy(double s = 1.0) :
            scale(s) { }

        [[nodiscard]] std::array<Point<double>, 4>
        calcQuadCorners(Size<double> const &win, Size<double> const &core) const override {
            // Map pixel dimensions to NDC dimensions directly using the provided scale
            double const ndc_half_w = (core.width * scale) / win.width;
            double const ndc_half_h = (core.height * scale) / win.height;

            return {
                {{-ndc_half_w, ndc_half_h},
                 {ndc_half_w, ndc_half_h},
                 {-ndc_half_w, -ndc_half_h},
                 {ndc_half_w, -ndc_half_h}}
            };
        }
    };

    /**
     * @brief "Zoom/Crop" - Scales content to fill the entire window.
     * Parts of the content will be cropped to maintain aspect ratio.
     */
    struct FillStrategy: public IPlacementStrategy {
        [[nodiscard]] std::array<Point<double>, 4>
        calcQuadCorners(Size<double> const &win, Size<double> const &core) const override {
            double const scale      = std::max(win.width / core.width, win.height / core.height);

            double const ndc_half_w = (core.width * scale) / win.width;
            double const ndc_half_h = (core.height * scale) / win.height;

            return {
                {{-ndc_half_w, ndc_half_h},
                 {ndc_half_w, ndc_half_h},
                 {-ndc_half_w, -ndc_half_h},
                 {ndc_half_w, -ndc_half_h}}
            };
        }
    };

    /**
     * @brief "Stretch" - Ignores aspect ratio. Content corners are
     * pinned exactly to the window corners (-1 to 1).
     */
    struct StretchStrategy: public IPlacementStrategy {
        [[nodiscard]] std::array<Point<double>, 4>
        calcQuadCorners(Size<double> const &, Size<double> const &) const override {
            return {
                {{-1.0, 1.0}, {1.0, 1.0}, {-1.0, -1.0}, {1.0, -1.0}}
            };
        }
    };

} // namespace Silver::Views