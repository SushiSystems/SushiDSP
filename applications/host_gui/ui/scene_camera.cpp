/**************************************************************************/
/* scene_camera.cpp                                                       */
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
 * @file scene_camera.cpp
 * @brief Implements the orbit camera's projection and its inverse onto a horizontal plane.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/scene_camera.hpp"

#include <algorithm>
#include <cmath>

namespace ui
{
    namespace
    {
        /// @brief Returns the dot product of two room vectors.
        double dot(const Point3& a, const Point3& b) noexcept
        {
            return a.x * b.x + a.y * b.y + a.z * b.z;
        }

        /// @brief Returns the cross product of two room vectors.
        Point3 cross(const Point3& a, const Point3& b) noexcept
        {
            return Point3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
        }

        /// @brief Returns a - b.
        Point3 minus(const Point3& a, const Point3& b) noexcept
        {
            return Point3{a.x - b.x, a.y - b.y, a.z - b.z};
        }

        /// @brief Returns a vector scaled to unit length; a zero vector is returned as it is.
        Point3 unit(const Point3& v) noexcept
        {
            const double length = std::sqrt(dot(v, v));
            return length > 0.0 ? Point3{v.x / length, v.y / length, v.z / length} : v;
        }
    } // namespace

    void SceneCamera::set_viewport(Vec2 origin, Vec2 size) noexcept
    {
        origin_ = origin;
        size_ = Vec2{std::max(size.x, 1.0f), std::max(size.y, 1.0f)};
    }

    void SceneCamera::look_at(const Point3& target, double distance) noexcept
    {
        target_ = target;
        distance_m_ = std::clamp(distance, K_MIN_DISTANCE, K_MAX_DISTANCE);
    }

    void SceneCamera::set_angles(double azimuth_rad, double elevation_rad) noexcept
    {
        azimuth_rad_ = azimuth_rad;
        elevation_rad_ = std::clamp(elevation_rad, K_MIN_ELEVATION, K_MAX_ELEVATION);
    }

    void SceneCamera::set_field_of_view(double radians) noexcept
    {
        field_of_view_rad_ = std::clamp(radians, 0.2, 2.4);
    }

    void SceneCamera::orbit(double azimuth_delta_rad, double elevation_delta_rad) noexcept
    {
        azimuth_rad_ += azimuth_delta_rad;
        elevation_rad_ = std::clamp(elevation_rad_ + elevation_delta_rad,
                                    std::min(elevation_rad_, K_MIN_ELEVATION), K_MAX_ELEVATION);
    }

    void SceneCamera::look_round(double azimuth_delta_rad, double elevation_delta_rad) noexcept
    {
        const Point3 before = view().eye_;
        azimuth_rad_ += azimuth_delta_rad;
        elevation_rad_ =
            std::clamp(elevation_rad_ + elevation_delta_rad, K_MIN_LOOK, K_MAX_ELEVATION);
        const Point3 drift = minus(before, view().eye_);
        target_ = {target_.x + drift.x, target_.y + drift.y, target_.z + drift.z};
    }

    void SceneCamera::move(const Point3& step) noexcept
    {
        const View seen = view();
        target_.x += step.x * seen.right_.x + step.y * seen.forward_.x;
        target_.y += step.x * seen.right_.y + step.y * seen.forward_.y;
        target_.z += step.x * seen.right_.z + step.y * seen.forward_.z + step.z;
    }

    void SceneCamera::pan(Vec2 pixels) noexcept
    {
        const View seen = view();
        const double metre = distance_m_ / focal_pixels();
        const double left = -metre * static_cast<double>(pixels.x);
        const double up = metre * static_cast<double>(pixels.y);
        target_.x += left * seen.right_.x + up * seen.up_.x;
        target_.y += left * seen.right_.y + up * seen.up_.y;
        target_.z += left * seen.right_.z + up * seen.up_.z;
    }

    void SceneCamera::zoom(double factor) noexcept
    {
        distance_m_ = std::clamp(distance_m_ * factor, K_MIN_DISTANCE, K_MAX_DISTANCE);
    }

    double SceneCamera::distance() const noexcept
    {
        return distance_m_;
    }

    const Point3& SceneCamera::target() const noexcept
    {
        return target_;
    }

    SceneCamera SceneCamera::seen_from(const Point3& origin) const noexcept
    {
        SceneCamera other = *this;
        other.target_ = minus(target_, origin);
        return other;
    }

    SceneCamera::View SceneCamera::view() const noexcept
    {
        const double flat = std::cos(elevation_rad_);
        View result;
        result.eye_ = Point3{target_.x + distance_m_ * flat * std::cos(azimuth_rad_),
                             target_.y + distance_m_ * flat * std::sin(azimuth_rad_),
                             target_.z + distance_m_ * std::sin(elevation_rad_)};
        result.forward_ = unit(minus(target_, result.eye_));
        result.right_ = unit(cross(result.forward_, Point3{0.0, 0.0, 1.0}));
        result.up_ = cross(result.right_, result.forward_);
        result.focal_ = focal_pixels();
        result.centre_x_ = static_cast<double>(origin_.x) + 0.5 * static_cast<double>(size_.x);
        result.centre_y_ = static_cast<double>(origin_.y) + 0.5 * static_cast<double>(size_.y);
        return result;
    }

    const Point3& SceneCamera::View::eye() const noexcept
    {
        return eye_;
    }

    double SceneCamera::View::depth_of(const Point3& world) const noexcept
    {
        return dot(minus(world, eye_), forward_);
    }

    SceneCamera::Projection SceneCamera::View::project(const Point3& world) const noexcept
    {
        const Point3 offset = minus(world, eye_);
        Projection result;
        result.depth = dot(offset, forward_);
        result.visible = result.depth > K_NEAR_PLANE;
        if (!result.visible)
        {
            return result;
        }
        const double scale = focal_ / result.depth;
        result.screen = Vec2{static_cast<float>(centre_x_ + dot(offset, right_) * scale),
                             static_cast<float>(centre_y_ - dot(offset, up_) * scale)};
        return result;
    }

    double SceneCamera::focal_pixels() const noexcept
    {
        return 0.5 * static_cast<double>(size_.y) / std::tan(0.5 * field_of_view_rad_);
    }

    SceneCamera::Projection SceneCamera::project(const Point3& world) const noexcept
    {
        return view().project(world);
    }

    bool SceneCamera::unproject_onto_plane(Vec2 screen, double height,
                                           Point3& world_out) const noexcept
    {
        const View seen = view();
        const double across = static_cast<double>(screen.x) - (origin_.x + 0.5 * size_.x);
        const double upward = (origin_.y + 0.5 * size_.y) - static_cast<double>(screen.y);
        const double focal = focal_pixels();
        const Point3 ray{seen.forward_.x * focal + seen.right_.x * across + seen.up_.x * upward,
                         seen.forward_.y * focal + seen.right_.y * across + seen.up_.y * upward,
                         seen.forward_.z * focal + seen.right_.z * across + seen.up_.z * upward};
        if (ray.z == 0.0)
        {
            return false;
        }
        const double along = (height - seen.eye_.z) / ray.z;
        if (along <= 0.0)
        {
            return false;
        }
        world_out = Point3{seen.eye_.x + along * ray.x, seen.eye_.y + along * ray.y, height};
        return true;
    }

    double SceneCamera::metres_per_pixel(const Point3& world) const noexcept
    {
        const Projection at = project(world);
        return at.visible ? at.depth / focal_pixels() : 0.0;
    }
} // namespace ui
