/**************************************************************************/
/* furniture_model.cpp                                                    */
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
 * @file furniture_model.cpp
 * @brief Implements the shapes of furniture, people, microphones and cabinets.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/furniture_model.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <utility>
#include <vector>

#include "ui/enum_table.hpp"
#include "ui/scene_solids.hpp"

namespace ui
{
    namespace
    {
        using SushiDSP::room::FurnitureId;

        /// @brief Holds a quarter turn.
        constexpr double K_QUARTER_TURN_RAD = 1.57079632679489661923;

        /// @brief Holds one box of a piece of furniture, as shares of its nominal box: from left
        /// to right, from the back to the front and from the floor up.
        struct Part
        {
                std::array<double, 2> across; ///< Holds the left and the right edge.
                std::array<double, 2> deep;   ///< Holds the back and the front edge.
                std::array<double, 2> high;   ///< Holds the lower and the upper edge.
                Color color;                  ///< Holds the color.
        };

        /// @brief Holds the colors people's clothes and heads take.
        constexpr std::array<Color, 6> K_CLOTHES = {rgba(74, 86, 116),  rgba(128, 62, 54),
                                                    rgba(66, 98, 82),   rgba(148, 120, 74),
                                                    rgba(92, 74, 104),  rgba(58, 60, 66)};
        constexpr std::array<Color, 3> K_SKINS = {rgba(214, 170, 136), rgba(158, 112, 82),
                                                  rgba(110, 76, 56)};

        using SushiDSP::room::MicrophoneKind;

        /// @brief Holds the measures of one microphone's body, in metres, and its colors.
        struct MicrophoneBody
        {
                MicrophoneKind kind; ///< Names the microphone.
                double length;       ///< Holds the length from the capsule to the plug.
                double thickness;    ///< Holds the body's thickness.
                double head_length;  ///< Holds how much of the length the head takes.
                double head_width;   ///< Holds the head's thickness.
                Color body;          ///< Holds the body's color.
                Color head;          ///< Holds the head's color.
        };

        /// @brief Lists the bodies in MicrophoneKind order.
        constexpr MicrophoneBody K_MICROPHONES[] = {
            {MicrophoneKind::FlatCondenser, 0.17, 0.034, 0.045, 0.034,
             rgba(178, 180, 184), rgba(84, 84, 88)},
            {MicrophoneKind::Ms57, 0.16, 0.038, 0.045, 0.048,
             rgba(74, 72, 74), rgba(150, 150, 154)},
            {MicrophoneKind::Dm421, 0.21, 0.056, 0.080, 0.066,
             rgba(40, 40, 42), rgba(88, 88, 92)},
            {MicrophoneKind::E960, 0.14, 0.052, 0.085, 0.076,
             rgba(48, 48, 52), rgba(196, 198, 202)},
            {MicrophoneKind::Ribbon4083, 0.15, 0.044, 0.095, 0.088,
             rgba(178, 180, 184), rgba(136, 116, 86)},
        };

        static_assert(is_in_enum_order(K_MICROPHONES, &MicrophoneBody::kind) &&
                          std::size(K_MICROPHONES) == SushiDSP::room::K_MICROPHONE_KIND_COUNT,
                      "every microphone has one body, in the enum's order");

        /// @brief Places a box of a thing that stands on the floor and is turned.
        /// @param right How far the box's middle is to the thing's right, seen from its front's
        /// back; `forward` toward its front.
        BoxPiece box_at(const FloorPlace& place, double right, double forward, double bottom,
                        const Point3& size, Color color)
        {
            const double cosine = std::cos(place.yaw_rad);
            const double sine = std::sin(place.yaw_rad);
            const Point3 centre{place.x_m + right * cosine - forward * sine,
                                place.y_m + right * sine + forward * cosine,
                                bottom + 0.5 * size.z};
            return BoxPiece{oriented_box(centre, place.yaw_rad, size.x, size.y, size.z), color};
        }

        /// @brief Builds a thing from its parts.
        SceneObject assemble(const FloorPlace& place, const std::array<float, 3>& box,
                             const std::vector<Part>& parts)
        {
            const Point3 size{static_cast<double>(box[0]), static_cast<double>(box[1]),
                              static_cast<double>(box[2])};
            SceneObject object;
            object.anchor = Point3{place.x_m, place.y_m, 0.5 * size.z};
            for (const Part& part : parts)
            {
                const Point3 part_size{(part.across[1] - part.across[0]) * size.x,
                                       (part.deep[1] - part.deep[0]) * size.y,
                                       (part.high[1] - part.high[0]) * size.z};
                object.pieces.push_back(
                    box_at(place, (0.5 * (part.across[0] + part.across[1]) - 0.5) * size.x,
                           (0.5 * (part.deep[0] + part.deep[1]) - 0.5) * size.y,
                           part.high[0] * size.z, part_size, part.color));
            }
            return object;
        }

        /// @brief Lists the parts of a two-seat sofa.
        std::vector<Part> sofa_parts(std::size_t)
        {
            const Color cloth = rgba(142, 64, 46);
            const Color cushion = mix(cloth, rgba(255, 255, 255), 0.10f);
            return {{{0.0, 1.0}, {0.0, 1.0}, {0.10, 0.44}, cloth},
                    {{0.0, 1.0}, {0.0, 0.26}, {0.44, 1.0}, cloth},
                    {{0.0, 0.10}, {0.26, 1.0}, {0.44, 0.68}, cloth},
                    {{0.90, 1.0}, {0.26, 1.0}, {0.44, 0.68}, cloth},
                    {{0.11, 0.495}, {0.27, 0.98}, {0.44, 0.56}, cushion},
                    {{0.505, 0.89}, {0.27, 0.98}, {0.44, 0.56}, cushion}};
        }

        /// @brief Lists the parts of a double bed.
        std::vector<Part> bed_parts(std::size_t)
        {
            const Color linen = rgba(226, 216, 198);
            return {{{0.0, 1.0}, {0.0, 1.0}, {0.10, 0.45}, rgba(112, 74, 46)},
                    {{0.0, 1.0}, {0.0, 0.035}, {0.45, 1.75}, rgba(112, 74, 46)},
                    {{0.02, 0.98}, {0.04, 0.99}, {0.45, 0.90}, linen},
                    {{0.0, 1.0}, {0.36, 1.0}, {0.90, 0.98}, rgba(72, 88, 112)},
                    {{0.08, 0.46}, {0.07, 0.26}, {0.90, 1.12}, rgba(244, 238, 226)},
                    {{0.54, 0.92}, {0.07, 0.26}, {0.90, 1.12}, rgba(244, 238, 226)}};
        }

        /// @brief Lists the parts of a desk.
        std::vector<Part> desk_parts(std::size_t)
        {
            const Color wood = rgba(158, 108, 66);
            return {{{0.0, 1.0}, {0.0, 1.0}, {0.94, 1.0}, wood},
                    {{0.0, 0.04}, {0.04, 0.96}, {0.0, 0.94}, wood},
                    {{0.96, 1.0}, {0.04, 0.96}, {0.0, 0.94}, wood},
                    {{0.66, 0.95}, {0.06, 0.94}, {0.44, 0.93}, mix(wood, rgba(0, 0, 0), 0.18f)}};
        }

        /// @brief Lists the parts of one wardrobe module.
        std::vector<Part> wardrobe_parts(std::size_t)
        {
            const Color wood = rgba(176, 134, 92);
            return {{{0.0, 1.0}, {0.0, 0.92}, {0.0, 1.0}, wood},
                    {{0.02, 0.98}, {0.92, 0.96}, {0.04, 0.985}, rgba(186, 149, 111)},
                    {{0.86, 0.90}, {0.96, 1.0}, {0.46, 0.58}, rgba(60, 46, 36)}};
        }

        /// @brief Lists the parts of an upholstered chair.
        std::vector<Part> chair_parts(std::size_t variant)
        {
            const Color cloth = variant % 7 == 3 ? rgba(118, 40, 36) : rgba(132, 46, 40);
            const Color leg = rgba(44, 34, 30);
            return {{{0.04, 0.96}, {0.06, 0.98}, {0.38, 0.52}, cloth},
                    {{0.04, 0.96}, {0.0, 0.14}, {0.38, 1.0}, cloth},
                    {{0.10, 0.90}, {0.14, 0.88}, {0.0, 0.38}, leg}};
        }

        /// @brief Lists the parts of a bookcase filled with books.
        std::vector<Part> bookcase_parts(std::size_t)
        {
            constexpr std::array<Color, 5> K_BOOKS = {rgba(150, 58, 44), rgba(62, 88, 118),
                                                      rgba(196, 162, 96), rgba(74, 104, 78),
                                                      rgba(206, 194, 170)};
            std::vector<Part> parts = {{{0.0, 1.0}, {0.0, 0.82}, {0.0, 1.0}, rgba(98, 66, 42)}};
            constexpr int K_SHELVES = 5;
            constexpr int K_BLOCKS = 5;
            for (int shelf = 0; shelf < K_SHELVES; ++shelf)
            {
                const double low = 0.05 + 0.19 * shelf;
                for (int block = 0; block < K_BLOCKS; ++block)
                {
                    const double left = 0.05 + 0.18 * block;
                    const int pick = (shelf * 3 + block * 2) % static_cast<int>(K_BOOKS.size());
                    const double tall = 0.11 + 0.012 * ((shelf + block * 2) % 4);
                    parts.push_back({{left, left + 0.17},
                                     {0.82, 0.98},
                                     {low, low + tall},
                                     K_BOOKS[static_cast<std::size_t>(pick)]});
                }
            }
            return parts;
        }

        /// @brief Lists the parts of a standing person.
        std::vector<Part> person_parts(Color clothes, Color skin)
        {
            return {{{0.20, 0.47}, {0.25, 0.75}, {0.0, 0.47}, rgba(44, 44, 56)},
                    {{0.53, 0.80}, {0.25, 0.75}, {0.0, 0.47}, rgba(44, 44, 56)},
                    {{0.12, 0.88}, {0.15, 0.85}, {0.47, 0.82}, clothes},
                    {{0.33, 0.67}, {0.18, 0.88}, {0.85, 1.0}, skin}};
        }

        /// @brief Returns the clothes of a person, one of a few in turn.
        Color clothes_of(std::size_t variant)
        {
            return K_CLOTHES[(variant * 5 + variant / 7) % K_CLOTHES.size()];
        }

        /// @brief Returns the skin of a person, one of a few in turn.
        Color skin_of(std::size_t variant)
        {
            return K_SKINS[(variant * 7 + variant / 5) % K_SKINS.size()];
        }

        /// @brief Holds one piece of furniture with what lists its parts.
        struct FurnitureRow
        {
                FurnitureId item;                                ///< Names the piece.
                std::vector<Part> (*parts)(std::size_t variant); ///< Lists its parts.
        };

        /// @brief Lists the furniture in FurnitureId order.
        constexpr FurnitureRow K_FURNITURE[] = {
            {FurnitureId::SofaTwoSeat, sofa_parts},
            {FurnitureId::BedDouble, bed_parts},
            {FurnitureId::Desk, desk_parts},
            {FurnitureId::WardrobeModule, wardrobe_parts},
            {FurnitureId::ChairUpholstered, chair_parts},
            {FurnitureId::BookcaseFilled, bookcase_parts},
            {FurnitureId::Person,
             [](std::size_t variant)
             {
                 return person_parts(clothes_of(variant), skin_of(variant));
             }},
        };

        static_assert(is_in_enum_order(K_FURNITURE, &FurnitureRow::item) &&
                          std::size(K_FURNITURE) == SushiDSP::room::K_FURNITURE_COUNT,
                      "every piece of furniture has one row, in the enum's order");

        /// @brief Returns a point moved along a direction on the floor and upward.
        Point3 moved(const Point3& from, double yaw_rad, double forward, double upward)
        {
            return Point3{from.x + forward * std::cos(yaw_rad),
                          from.y + forward * std::sin(yaw_rad), from.z + upward};
        }

        /// @brief Builds a rectangle on a cabinet's front, a little before the baffle.
        DecalPiece front_plate(const SushiDSP::Room::Pose& pose, double width, double height,
                               double raise, Color color)
        {
            constexpr double K_PROUD = 0.004;
            const Point3 centre =
                moved({pose.position.x, pose.position.y, pose.position.z}, pose.yaw_rad, K_PROUD,
                      raise);
            const double left_x = -std::sin(pose.yaw_rad);
            const double left_y = std::cos(pose.yaw_rad);
            const auto corner = [&](double aside, double above)
            {
                return Point3{centre.x + left_x * aside, centre.y + left_y * aside,
                              centre.z + above};
            };
            const double half_width = 0.5 * width;
            const double half_height = 0.5 * height;
            return DecalPiece{{corner(-half_width, -half_height), corner(half_width, -half_height),
                               corner(half_width, half_height), corner(-half_width, half_height)},
                              Point3{std::cos(pose.yaw_rad), std::sin(pose.yaw_rad), 0.0},
                              color};
        }
    } // namespace

    SceneObject furniture_object(FurnitureId item, const FloorPlace& place, std::size_t variant)
    {
        return assemble(place, SushiDSP::room::furniture(item).box_m,
                        K_FURNITURE[static_cast<std::size_t>(item)].parts(variant));
    }

    SceneObject seated_person(const FloorPlace& place, std::size_t variant)
    {
        SceneObject object = furniture_object(FurnitureId::ChairUpholstered, place, variant);
        object.pieces.push_back(box_at(place, 0.0, 0.02, 0.46, {0.42, 0.26, 0.56},
                                       clothes_of(variant)));
        object.pieces.push_back(box_at(place, 0.0, 0.02, 1.06, {0.18, 0.20, 0.24},
                                       skin_of(variant)));
        return object;
    }

    SceneObject listener_object(const SushiDSP::Room::Pose& pose)
    {
        // The ears stand at 0.93 of a person's height.
        const auto height = static_cast<float>(pose.position.z / 0.93);
        const FloorPlace place{pose.position.x, pose.position.y,
                               pose.yaw_rad - K_QUARTER_TURN_RAD};
        SceneObject object = assemble(place, {0.50f, 0.30f, height},
                                      person_parts(rgba(226, 73, 47), K_SKINS[0]));
        const double ears = pose.position.z;
        object.pieces.push_back(box_at(place, -0.10, 0.0, ears - 0.05, {0.04, 0.10, 0.11},
                                       rgba(30, 26, 26)));
        object.pieces.push_back(box_at(place, 0.10, 0.0, ears - 0.05, {0.04, 0.10, 0.11},
                                       rgba(30, 26, 26)));
        return object;
    }

    SceneObject microphone_object(const SushiDSP::Room::MicrophonePlacement& microphone)
    {
        const SushiDSP::Room::Pose& pose = microphone.pose;
        const MicrophoneBody& look = K_MICROPHONES[static_cast<std::size_t>(microphone.kind)];
        constexpr double K_REACH = 0.55;
        const Color steel = rgba(36, 32, 32);
        const Point3 capsule{pose.position.x, pose.position.y, pose.position.z};
        const Point3 tail = moved(capsule, pose.yaw_rad, -look.length, 0.0);
        const Point3 pole_top = moved(capsule, pose.yaw_rad, -K_REACH, 0.06);
        const Point3 foot{pole_top.x, pole_top.y, 0.0};
        SceneObject object;
        object.anchor = capsule;
        object.ordered = true;
        for (int leg = 0; leg < 3; ++leg)
        {
            const double turn = pose.yaw_rad + (4.0 * leg + 2.0) * K_QUARTER_TURN_RAD / 3.0;
            object.pieces.push_back(RodPiece{Point3{foot.x, foot.y, 0.09},
                                             moved(foot, turn, 0.24, 0.01), 0.022, steel});
        }
        object.pieces.push_back(RodPiece{foot, pole_top, 0.024, steel});
        object.pieces.push_back(RodPiece{pole_top, tail, 0.018, steel});
        object.pieces.push_back(RodPiece{tail, capsule, look.thickness, look.body});
        object.pieces.push_back(RodPiece{moved(capsule, pose.yaw_rad, -look.head_length, 0.0),
                                         capsule, look.head_width, look.head});
        return object;
    }

    SceneObject cabinet_object(const SushiDSP::Room::SourcePlacement& source,
                               const PanelSkin& dress, bool with_head)
    {
        const SushiDSP::room::CabinetGeometry& cabinet = source.cabinet;
        const SceneBox box = cabinet_box(source.pose, cabinet);
        SceneObject object;
        object.anchor = Point3{0.5 * (box[0].x + box[6].x), 0.5 * (box[0].y + box[6].y),
                               0.5 * (box[0].z + box[6].z)};
        object.ordered = true;
        const double depth = std::hypot(box[1].x - box[0].x, box[1].y - box[0].y);
        object.pieces.push_back(BoxPiece{box, mix(dress.body, rgba(255, 255, 255), 0.08f)});
        object.pieces.push_back(front_plate(source.pose, cabinet.baffle_width_m - 0.05,
                                            cabinet.height_m - 0.05, 0.0, dress.plate_bottom));
        object.pieces.push_back(front_plate(source.pose, cabinet.baffle_width_m - 0.075,
                                            cabinet.height_m - 0.075, 0.0,
                                            mix(dress.cloth, rgba(255, 255, 255), 0.05f)));
        const Point3 facing{std::cos(source.pose.yaw_rad), std::sin(source.pose.yaw_rad), 0.0};
        for (std::uint32_t driver = 0; driver < cabinet.driver_count(); ++driver)
        {
            const auto rim = cone_outline(source.pose, cabinet, driver);
            const Point3 centre = cone_centre(source.pose, cabinet, driver);
            DecalPiece cone{{rim.begin(), rim.end()}, facing, rgba(0, 0, 0, 74)};
            DecalPiece cap{{}, facing, rgba(0, 0, 0, 90)};
            for (const Point3& point : cone.corners)
            {
                cap.corners.push_back(Point3{centre.x + 0.32 * (point.x - centre.x),
                                             centre.y + 0.32 * (point.y - centre.y),
                                             centre.z + 0.32 * (point.z - centre.z)});
            }
            object.pieces.push_back(std::move(cone));
            object.pieces.push_back(std::move(cap));
        }
        if (with_head)
        {
            constexpr double K_HEAD_WIDTH = 0.62;
            constexpr double K_HEAD_HEIGHT = 0.25;
            const double top = source.pose.position.z + 0.5 * cabinet.height_m;
            const double head_depth = 0.75 * depth;
            const Point3 centre = moved({source.pose.position.x, source.pose.position.y, top},
                                        source.pose.yaw_rad, -0.5 * depth, 0.5 * K_HEAD_HEIGHT);
            object.pieces.push_back(BoxPiece{oriented_box(centre, source.pose.yaw_rad, head_depth,
                                                          K_HEAD_WIDTH, K_HEAD_HEIGHT),
                                             mix(dress.body, rgba(255, 255, 255), 0.08f)});
            SushiDSP::Room::Pose front = source.pose;
            front.position.x = centre.x + 0.5 * head_depth * facing.x;
            front.position.y = centre.y + 0.5 * head_depth * facing.y;
            front.position.z = centre.z;
            object.pieces.push_back(
                front_plate(front, K_HEAD_WIDTH - 0.05, 0.10, 0.05, dress.cloth));
            object.pieces.push_back(
                front_plate(front, K_HEAD_WIDTH - 0.05, 0.08, -0.06, dress.plate_top));
        }
        return object;
    }
} // namespace ui
