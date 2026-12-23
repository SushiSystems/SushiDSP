/**************************************************************************/
/* timeline_scale.cpp                                                     */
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
 * @file timeline_scale.cpp
 * @brief Implements the zoom and the scroll of the timeline.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/timeline_scale.hpp"

#include <algorithm>
#include <cmath>

namespace ui
{
    namespace
    {
        /// @brief Holds the narrowest and the widest zoom, in units a frame covers.
        constexpr double K_MINIMUM_ZOOM = 0.00002;
        constexpr double K_MAXIMUM_ZOOM = 0.2;

        /// @brief Holds the share of a view left free before a frame brought into it.
        constexpr float K_LEAD = 0.08f;

        /// @brief Returns a zoom inside its limits.
        double within_limits(double zoom)
        {
            return std::clamp(zoom, K_MINIMUM_ZOOM, K_MAXIMUM_ZOOM);
        }
    } // namespace

    void TimelineScale::set_pixels_per_frame(double pixels_per_frame)
    {
        if (!std::isfinite(pixels_per_frame) || pixels_per_frame <= 0.0)
        {
            return;
        }

        pixels_per_frame_ = pixels_per_frame;
    }

    double TimelineScale::pixels_per_frame() const
    {
        return pixels_per_frame_;
    }

    void TimelineScale::set_scroll_frames(std::uint64_t frames)
    {
        scroll_frames_ = frames;
    }

    std::uint64_t TimelineScale::scroll_frames() const
    {
        return scroll_frames_;
    }

    float TimelineScale::x_of(std::uint64_t frame) const
    {
        const double offset = static_cast<double>(frame) - static_cast<double>(scroll_frames_);
        return static_cast<float>(offset * pixels_per_frame_);
    }

    std::uint64_t TimelineScale::frame_of_x(float x) const
    {
        const double frames =
            static_cast<double>(x) / pixels_per_frame_ + static_cast<double>(scroll_frames_);

        if (!(frames > 0.0))
        {
            return 0;
        }

        return static_cast<std::uint64_t>(std::llround(frames));
    }

    void zoom_about(TimelineScale& scale, float x, double factor)
    {
        const std::uint64_t anchor = scale.frame_of_x(x);
        const double zoom = within_limits(scale.pixels_per_frame() * factor);
        scale.set_pixels_per_frame(zoom);
        const double origin = static_cast<double>(anchor) - static_cast<double>(x) / zoom;
        scale.set_scroll_frames(origin > 0.0 ? static_cast<std::uint64_t>(origin) : 0u);
    }

    void scroll_by(TimelineScale& scale, float units)
    {
        const double moved = static_cast<double>(scale.scroll_frames()) +
                             static_cast<double>(units) / scale.pixels_per_frame();
        scale.set_scroll_frames(moved > 0.0 ? static_cast<std::uint64_t>(moved) : 0u);
    }

    void show_first(TimelineScale& scale, std::uint64_t frames, float width)
    {
        const double wanted = static_cast<double>(std::max<std::uint64_t>(frames, 1u));
        scale.set_pixels_per_frame(within_limits(static_cast<double>(width) / wanted));
        scale.set_scroll_frames(0);
    }

    void bring_into_view(TimelineScale& scale, std::uint64_t frame, float width)
    {
        const float x = scale.x_of(frame);
        if (x < 0.0f || x > width)
        {
            scroll_by(scale, x - K_LEAD * width);
        }
    }
} // namespace ui
