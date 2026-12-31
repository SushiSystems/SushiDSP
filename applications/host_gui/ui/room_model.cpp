/**************************************************************************/
/* room_model.cpp                                                         */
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
 * @file room_model.cpp
 * @brief Implements the room's faces and the things that stand in it.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/room_model.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#include "ui/cabinet_model.hpp"

namespace ui
{
    namespace
    {
        using SushiDSP::room::FurnitureId;
        using SushiDSP::room::RoomScene;

        /// @brief Holds a quarter turn.
        constexpr double K_QUARTER_TURN_RAD = 1.57079632679489661923;

        /// @brief Holds the least number of chairs or people that sit or stand in rows.
        constexpr double K_ROW_CROWD = 6.0;

        /// @brief Holds how near a spread thing may stand to gear, in metres.
        constexpr double K_CLEARANCE = 0.9;

        /// @brief Counts the furnishings of one row that have no place.
        std::size_t unplaced(const RoomScene& shell, FurnitureId item)
        {
            double count = 0.0;
            for (std::uint32_t index = 0; index < shell.furnishing_count; ++index)
            {
                const RoomScene::Furnishing& entry = shell.furnishings[index];
                count += entry.item == item && !entry.placed ? entry.quantity : 0.0;
            }
            return static_cast<std::size_t>(std::lround(std::max(0.0, count)));
        }

        /// @brief Lists the floor points nothing may be spread on: the gear and the listener.
        std::vector<Point3> gear_points(const SushiDSP::Room::Arrangement& arrangement)
        {
            std::vector<Point3> points;
            for (const SushiDSP::Room::SourcePlacement& source : arrangement.sources())
            {
                points.push_back({source.pose.position.x, source.pose.position.y, 0.0});
            }
            for (const SushiDSP::Room::MicrophonePlacement& mic : arrangement.microphones())
            {
                points.push_back({mic.pose.position.x, mic.pose.position.y, 0.0});
            }
            points.push_back({arrangement.listener().position.x,
                              arrangement.listener().position.y, 0.0});
            return points;
        }

        /// @brief Reports whether a place is clear of every point.
        bool is_clear(const std::vector<Point3>& points, double x, double y, double distance)
        {
            return std::none_of(points.begin(), points.end(),
                                [&](const Point3& point)
                                {
                                    return std::hypot(point.x - x, point.y - y) < distance;
                                });
        }

        /// @brief Lists places in rows across the room, from the cabinets' end to the other.
        std::vector<FloorPlace> rows_of(const RoomScene& shell, const std::vector<Point3>& taken,
                                        std::size_t count)
        {
            constexpr double K_START = 0.24;
            constexpr double K_MARGIN = 0.7;
            constexpr double K_SHOULDER = 0.42;
            const double first = K_START * shell.dimensions.x;
            const double depth = shell.dimensions.x - K_MARGIN - first;
            const double width = shell.dimensions.y - 2.0 * K_MARGIN;
            double row_step = 1.05;
            double seat_step = 0.68;
            std::vector<FloorPlace> places;
            for (; seat_step > K_SHOULDER; row_step *= 0.92, seat_step *= 0.94)
            {
                places.clear();
                const int seats = static_cast<int>(width / seat_step) + 1;
                for (double x = first; x <= first + depth && places.size() < count; x += row_step)
                {
                    for (int seat = 0; seat < seats && places.size() < count; ++seat)
                    {
                        const double y = 0.5 * shell.dimensions.y +
                                         (static_cast<double>(seat) - 0.5 * (seats - 1)) *
                                             seat_step;
                        // An aisle runs down the middle of a wide room.
                        const bool aisle =
                            width > 9.0 && std::fabs(y - 0.5 * shell.dimensions.y) < 0.6;
                        if (!aisle && is_clear(taken, x, y, K_CLEARANCE))
                        {
                            // The front of the row looks toward the cabinets, along -x.
                            places.push_back({x, y, K_QUARTER_TURN_RAD});
                        }
                    }
                }
                if (places.size() >= count)
                {
                    break;
                }
            }
            return places;
        }

        /// @brief Holds the floor a thing covers, its sides along the walls.
        struct Footprint
        {
                double x = 0.0;      ///< Holds its middle across the room.
                double y = 0.0;      ///< Holds its middle along the depth.
                double half_x = 0.0; ///< Holds half its side along x.
                double half_y = 0.0; ///< Holds half its side along y.
        };

        /// @brief Returns the floor a box covers in a place.
        Footprint footprint_of(const std::array<float, 3>& box, const FloorPlace& place)
        {
            const double along = std::fabs(std::cos(place.yaw_rad));
            const double across = std::fabs(std::sin(place.yaw_rad));
            const double width = 0.5 * static_cast<double>(box[0]);
            const double depth = 0.5 * static_cast<double>(box[1]);
            return {place.x_m, place.y_m, along * width + across * depth,
                    across * width + along * depth};
        }

        /// @brief Returns the gap between two footprints, zero when they touch or overlap.
        double gap_between(const Footprint& left, const Footprint& right)
        {
            const double x = std::fabs(left.x - right.x) - left.half_x - right.half_x;
            const double y = std::fabs(left.y - right.y) - left.half_y - right.half_y;
            return std::hypot(std::max(0.0, x), std::max(0.0, y));
        }

        /// @brief Stands furniture with its back to a wall, clear of what is in the room.
        class WallWalk
        {
            public:
                /// @brief Reads what stands in the room already.
                explicit WallWalk(const SushiDSP::Room::Arrangement& arrangement)
                    : dimensions_(arrangement.shell().dimensions)
                {
                    for (const SushiDSP::Room::SourcePlacement& source : arrangement.sources())
                    {
                        keep_clear(source.pose.position, K_CABINET_CLEARANCE);
                    }
                    for (const SushiDSP::Room::MicrophonePlacement& mic : arrangement.microphones())
                    {
                        keep_clear(mic.pose.position, K_PERSON_CLEARANCE);
                    }
                    keep_clear(arrangement.listener().position, K_PERSON_CLEARANCE);
                    const RoomScene& shell = arrangement.shell();
                    for (std::uint32_t index = 0; index < shell.furnishing_count; ++index)
                    {
                        const RoomScene::Furnishing& entry = shell.furnishings[index];
                        if (entry.placed)
                        {
                            taken_.push_back(
                                footprint_of(SushiDSP::room::furniture(entry.item).box_m,
                                             {entry.x_m, entry.y_m, entry.yaw_rad}));
                        }
                    }
                }

                /// @brief Goes back to the first wall, for things of another size.
                void start_over() noexcept
                {
                    wall_ = 0;
                    along_ = K_CORNER;
                }

                /// @brief Finds the next free stretch for a box and takes it.
                /// @return False when no wall has room for it.
                bool next(const std::array<float, 3>& box, FloorPlace& place)
                {
                    constexpr double K_GAP = 0.06;
                    constexpr double K_STEP = 0.05;
                    const auto width = static_cast<double>(box[0]);
                    const auto depth = static_cast<double>(box[1]);
                    for (; wall_ < K_WALLS; ++wall_, along_ = K_CORNER)
                    {
                        // The stretch beside the cabinets' wall stays free.
                        const double length = wall_ == 1 ? dimensions_.y - K_CORNER
                                                         : 0.8 * dimensions_.x;
                        for (; along_ + width <= length; along_ += K_STEP)
                        {
                            const FloorPlace found =
                                stand(along_ + 0.5 * width, 0.5 * depth + 0.06);
                            const Footprint floor = footprint_of(box, found);
                            if (is_free(floor, K_GAP))
                            {
                                taken_.push_back(floor);
                                place = found;
                                return true;
                            }
                        }
                    }
                    return false;
                }

            private:
                static constexpr int K_WALLS = 3;
                static constexpr double K_CORNER = 0.1;
                static constexpr double K_CABINET_CLEARANCE = 0.45;
                static constexpr double K_PERSON_CLEARANCE = 0.2;

                /// @brief Keeps a square round a point free.
                void keep_clear(const SushiDSP::room::Vec3& point, double reach)
                {
                    taken_.push_back({point.x, point.y, reach, reach});
                }

                /// @brief Reports whether nothing stands nearer to a footprint than a gap.
                bool is_free(const Footprint& floor, double gap) const
                {
                    return std::none_of(taken_.begin(), taken_.end(),
                                        [&floor, gap](const Footprint& other)
                                        {
                                            return gap_between(floor, other) < gap - 1.0e-9;
                                        });
                }

                /// @brief Returns the place at a distance along the wall and off it. The first wall
                /// is the one the camera looks at, so tall furniture hides nothing there.
                FloorPlace stand(double along, double off) const
                {
                    switch (wall_)
                    {
                    case 0:
                        return {dimensions_.x - along, dimensions_.y - off,
                                2.0 * K_QUARTER_TURN_RAD};
                    case 1:
                        return {dimensions_.x - off, along, K_QUARTER_TURN_RAD};
                    default:
                        return {dimensions_.x - along, off, 0.0};
                    }
                }

                SushiDSP::room::Vec3 dimensions_;
                std::vector<Footprint> taken_;
                int wall_ = 0;
                double along_ = K_CORNER;
        };

        /// @brief Lists the furniture in the order it is stood: what hides a cabinet first, for the
        /// far wall, then what covers the most floor.
        std::array<FurnitureId, SushiDSP::room::K_FURNITURE_COUNT> standing_order()
        {
            constexpr float K_HIDES_A_CABINET_M = 1.2f;
            std::array<FurnitureId, SushiDSP::room::K_FURNITURE_COUNT> items{};
            for (std::size_t row = 0; row < items.size(); ++row)
            {
                items[row] = static_cast<FurnitureId>(row);
            }
            std::stable_sort(items.begin(), items.end(),
                             [](FurnitureId left, FurnitureId right)
                             {
                                 const std::array<float, 3>& a =
                                     SushiDSP::room::furniture(left).box_m;
                                 const std::array<float, 3>& b =
                                     SushiDSP::room::furniture(right).box_m;
                                 const bool a_hides = a[2] > K_HIDES_A_CABINET_M;
                                 const bool b_hides = b[2] > K_HIDES_A_CABINET_M;
                                 return a_hides != b_hides ? a_hides : a[0] * a[1] > b[0] * b[1];
                             });
            return items;
        }
    } // namespace

    std::vector<SpreadItem> spread_out(const SushiDSP::Room::Arrangement& arrangement,
                                       std::size_t most)
    {
        const RoomScene& shell = arrangement.shell();
        const std::vector<Point3> gear = gear_points(arrangement);
        std::vector<SpreadItem> spread;
        const std::size_t chairs = unplaced(shell, FurnitureId::ChairUpholstered);
        const std::size_t people = unplaced(shell, FurnitureId::Person);
        const bool rows = static_cast<double>(std::max(chairs, people)) >= K_ROW_CROWD;
        if (rows)
        {
            const std::vector<FloorPlace> places =
                rows_of(shell, gear, std::min(most, std::max(chairs, people)));
            for (std::size_t index = 0; index < places.size(); ++index)
            {
                const bool person = index < people;
                const bool chair = index < chairs;
                spread.push_back({person ? FurnitureId::Person : FurnitureId::ChairUpholstered,
                                  places[index], person && chair});
            }
        }
        WallWalk walk(arrangement);
        for (const FurnitureId item : standing_order())
        {
            if (rows && (item == FurnitureId::ChairUpholstered || item == FurnitureId::Person))
            {
                continue;
            }
            const std::array<float, 3>& box = SushiDSP::room::furniture(item).box_m;
            FloorPlace place;
            walk.start_over();
            for (std::size_t count = unplaced(shell, item);
                 count > 0 && spread.size() < most && walk.next(box, place); --count)
            {
                spread.push_back({item, place, false});
            }
        }
        return spread;
    }

    std::vector<SceneObject> room_objects(const SushiDSP::Room::Arrangement& arrangement,
                                          const std::vector<CabinetLook>& looks, std::size_t most)
    {
        const RoomScene& shell = arrangement.shell();
        std::vector<SceneObject> objects;
        for (const SushiDSP::Room::SourcePlacement& source : arrangement.sources())
        {
            const auto look = std::find_if(looks.begin(), looks.end(),
                                           [&source](const CabinetLook& candidate)
                                           {
                                               return candidate.id == source.id;
                                           });
            const bool dressed = look != looks.end();
            CabinetDetail detail;
            if (dressed && look->head)
            {
                detail.head = look->head_dress;
            }
            objects.push_back(
                cabinet_object(source, dressed ? look->dress : panel_table().front().skin, detail));
        }
        for (const SushiDSP::Room::MicrophonePlacement& microphone : arrangement.microphones())
        {
            objects.push_back(microphone_object(microphone));
        }
        objects.push_back(listener_object(arrangement.listener()));
        for (std::uint32_t index = 0; index < shell.furnishing_count; ++index)
        {
            const RoomScene::Furnishing& entry = shell.furnishings[index];
            if (entry.placed)
            {
                objects.push_back(
                    furniture_object(entry.item, {entry.x_m, entry.y_m, entry.yaw_rad}, index));
            }
        }
        std::size_t variant = 0;
        for (const SpreadItem& item : spread_out(arrangement, most))
        {
            ++variant;
            objects.push_back(item.seated ? seated_person(item.place, variant)
                                          : furniture_object(item.item, item.place, variant));
        }
        return objects;
    }
} // namespace ui
