/**************************************************************************/
/* driver_field.cpp                                                       */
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
 * @file driver_field.cpp
 * @brief Lays the cones out as elements and evaluates each one's path to a receiver.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/room/driver_field.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>

#include <SushiDSP/nodes/room/cabinet_directivity.hpp>
#include <SushiDSP/nodes/room/open_back.hpp>

namespace SushiDSP::room
{
    namespace
    {
        /// @brief Holds pi.
        constexpr double K_PI = 3.14159265358979323846;

        /// @brief Counts the elements on a cone's ring.
        constexpr std::uint32_t K_RING_ELEMENTS = DriverField::K_CONE_ELEMENTS - 1u;
    } // namespace

    DriverField::DriverField(const CabinetGeometry& geometry) : geometry_(geometry)
    {
        const CabinetDirectivity directivity(geometry);
        rear_ = directivity.rear_response();
        const BandResponse back = OpenBack(geometry).strengths();
        const double cones = static_cast<double>(std::max(geometry.driver_count(), 1u));
        for (std::size_t band = 0; band < K_BAND_COUNT; ++band)
        {
            const double centre = centre_share(K_BAND_CENTRES_HZ[band]);
            centre_share_.gain[band] = static_cast<float>(centre / cones);
            ring_share_.gain[band] =
                static_cast<float>((1.0 - centre) / (static_cast<double>(K_RING_ELEMENTS) * cones));
            back_share_.gain[band] = back.gain[band] / static_cast<float>(K_BACK_ELEMENTS);
        }
    }

    double DriverField::centre_share(double frequency_hz) const noexcept
    {
        // The centre disc holds one element's part of the whole cone's area.
        const double disc_radius =
            geometry_.cone_radius_m / std::sqrt(static_cast<double>(K_CONE_ELEMENTS));
        const double effective = CabinetDirectivity(geometry_).effective_radius(frequency_hz);
        if (!(effective > disc_radius))
        {
            return 1.0;
        }
        const double ratio = disc_radius / effective;
        return ratio * ratio;
    }

    std::uint32_t DriverField::cone_elements() const noexcept
    {
        return geometry_.driver_count() * K_CONE_ELEMENTS;
    }

    std::uint32_t DriverField::element_count() const noexcept
    {
        return cone_elements() + (geometry_.back_opening > 0.0 ? K_BACK_ELEMENTS : 0u);
    }

    Vec3 DriverField::element_place(std::uint32_t element) const noexcept
    {
        if (element >= cone_elements())
        {
            // Each element stands in the middle of its quarter of the opening.
            const std::uint32_t quarter = element - cone_elements();
            const double left = (static_cast<double>(quarter % 2u) - 0.5) * 0.5;
            const double up = (static_cast<double>(quarter / 2u) - 0.5) * 0.5;
            return Vec3{-geometry_.depth_m, left * geometry_.baffle_width_m,
                        up * geometry_.back_opening * geometry_.height_m};
        }
        const std::uint32_t driver = element / K_CONE_ELEMENTS;
        const std::uint32_t point = element % K_CONE_ELEMENTS;
        double left = geometry_.driver_left_m(driver);
        double up = geometry_.driver_up_m(driver);
        if (point > 0u)
        {
            const double angle =
                2.0 * K_PI * static_cast<double>(point - 1u) / static_cast<double>(K_RING_ELEMENTS);
            const double radius = K_RING_RADIUS_RATIO * geometry_.cone_radius_m;
            left += radius * std::cos(angle);
            up += radius * std::sin(angle);
        }
        return Vec3{0.0, left, up};
    }

    Vec3 DriverField::element_position(const Vec3& source, double yaw_rad,
                                       std::uint32_t element) const noexcept
    {
        const Vec3 place = element_place(element);
        // The cabinet's left is its forward turned a quarter turn counter-clockwise.
        return Vec3{source.x + std::cos(yaw_rad) * place.x - std::sin(yaw_rad) * place.y,
                    source.y + std::sin(yaw_rad) * place.x + std::cos(yaw_rad) * place.y,
                    source.z + place.z};
    }

    double DriverField::way_round(const Vec3& element, double forward, double left,
                                  double up) const noexcept
    {
        const double half_width = 0.5 * geometry_.baffle_width_m;
        const double half_height = 0.5 * geometry_.height_m;
        const auto over = [this, forward](double to_edge, double from_edge, double drift)
        {
            return std::hypot(to_edge + geometry_.depth_m + std::hypot(from_edge, forward), drift);
        };
        const double drift_up = up - element.z;
        const double drift_left = left - element.y;
        return std::min({over(half_width - element.y, left - half_width, drift_up),
                         over(half_width + element.y, left + half_width, drift_up),
                         over(half_height - element.z, up - half_height, drift_left),
                         over(half_height + element.z, up + half_height, drift_left)});
    }

    BandResponse DriverField::element_share(std::uint32_t element) const noexcept
    {
        if (element >= cone_elements())
        {
            return back_share_;
        }
        return element % K_CONE_ELEMENTS == 0u ? centre_share_ : ring_share_;
    }

    DriverField::Field DriverField::toward(const Vec3& source, double yaw_rad,
                                           const Vec3& receiver) const noexcept
    {
        Field field{};
        field.count = element_count();
        const double forward_x = std::cos(yaw_rad);
        const double forward_y = std::sin(yaw_rad);
        for (std::uint32_t element = 0; element < field.count; ++element)
        {
            const Vec3 position = element_position(source, yaw_rad, element);
            const double dx = receiver.x - position.x;
            const double dy = receiver.y - position.y;
            const double dz = receiver.z - position.z;
            const double length = std::sqrt(dx * dx + dy * dy + dz * dz);
            Arrival& arrival = field.arrivals[element];
            arrival.distance_m = std::max(length, K_MIN_DISTANCE_M);
            arrival.direction = length > 0.0 ? Vec3{dx / length, dy / length, dz / length}
                                             : Vec3{forward_x, forward_y, 0.0};
            arrival.gain = element_share(element);
            const bool is_back = element >= cone_elements();
            arrival.polarity = is_back ? -1.0 : 1.0;
            const double forward = dx * forward_x + dy * forward_y;
            const Vec3 place = element_place(element);
            const double ahead = forward + place.x;
            if (is_back && ahead > 0.0)
            {
                const double left = dy * forward_x - dx * forward_y + place.y;
                arrival.distance_m = way_round(place, ahead, left, dz + place.z);
            }
            // What stands on the far side of the box hears it round the edges.
            if (is_back ? forward > 0.0 : forward < 0.0)
            {
                for (std::size_t band = 0; band < K_BAND_COUNT; ++band)
                {
                    arrival.gain.gain[band] *= rear_.gain[band];
                }
            }
        }
        std::stable_sort(field.arrivals.begin(),
                         field.arrivals.begin() + static_cast<std::ptrdiff_t>(field.count),
                         [](const Arrival& a, const Arrival& b) noexcept
                         {
                             return a.distance_m < b.distance_m;
                         });
        return field;
    }
} // namespace SushiDSP::room
