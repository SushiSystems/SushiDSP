/**************************************************************************/
/* timeline_scale.hpp                                                     */
/**************************************************************************/
/*                          This file is part of:                         */
/*                                SushiDSP                                */
/*                https://github.com/SushiSystems/SushiDSP                */
/*                         https://sushisystems.io                        */
/**************************************************************************/
/* Copyright (c) 2026-present Mustafa Garip & Sushi Systems               */
/*                                                                        */
/* Licensed under the Apache License, Version 2.0 (the "License"); you    */
/* may not use this file except in compliance with the License. You may   */
/* obtain a copy of the License at                                        */
/*                                                                        */
/*     https://www.apache.org/licenses/LICENSE-2.0                        */
/*                                                                        */
/* Unless required by applicable law or agreed to in writing, software    */
/* distributed under the License is distributed on an "AS IS" BASIS,      */
/* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or        */
/* implied. See the License for the specific language governing           */
/* permissions and limitations under the License.                         */
/**************************************************************************/


/**
 * @file timeline_scale.hpp
 * @brief Declares the zoom and the scroll of the timeline.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>

namespace ui
{
    /// @brief Converts between timeline frames and canvas units. The ruler, a clip's rectangle and
    /// a dropped file's landing frame all go through this one object, so a clip is never drawn off
    /// the bar it plays on.
    class TimelineScale
    {
        public:
            /// @brief Sets the zoom, in units a frame covers.
            /// @param pixels_per_frame A value that is not finite and greater than zero leaves the
            /// zoom as it was.
            void set_pixels_per_frame(double pixels_per_frame);

            /// @brief Returns the zoom, in units a frame covers.
            double pixels_per_frame() const;

            /// @brief Sets the frame the canvas draws at x zero.
            void set_scroll_frames(std::uint64_t frames);

            /// @brief Returns the frame the canvas draws at x zero.
            std::uint64_t scroll_frames() const;

            /// @brief Returns the canvas x a frame is drawn at, negative left of the scroll origin.
            float x_of(std::uint64_t frame) const;

            /// @brief Returns the frame a canvas x lands on, clamped at frame zero so a pointer
            /// left of the origin never wraps into a huge frame.
            std::uint64_t frame_of_x(float x) const;

        private:
            /// @brief Holds the zoom, in units a frame covers.
            double pixels_per_frame_{0.002};

            /// @brief Holds the frame the canvas draws at x zero.
            std::uint64_t scroll_frames_{0};
    };

    /// @brief Holds what one zoom step multiplies the units a frame covers by.
    inline constexpr double K_ZOOM_STEP = 1.25;

    /// @brief Zooms about a point, so that the frame under it stays under it.
    /// @param x The canvas x to hold still.
    /// @param factor What the zoom is multiplied by.
    void zoom_about(TimelineScale& scale, float x, double factor);

    /// @brief Scrolls the canvas, no further left than frame zero.
    /// @param units Positive moves towards later frames.
    void scroll_by(TimelineScale& scale, float units);

    /// @brief Zooms so that the first frames of the timeline fill a width.
    void show_first(TimelineScale& scale, std::uint64_t frames, float width);

    /// @brief Scrolls a canvas of a width so that a frame it does not show stands near its left.
    void bring_into_view(TimelineScale& scale, std::uint64_t frame, float width);
} // namespace ui
