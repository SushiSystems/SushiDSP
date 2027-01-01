/**************************************************************************/
/* cabinet_model.cpp                                                      */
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
 * @file cabinet_model.cpp
 * @brief Implements the shape of a cabinet.
 * @author Mustafa Garip
 */

#include "ui/cabinet_model.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <utility>

#include "ui/scene_solids.hpp"

namespace ui
{
    namespace
    {
        using SushiDSP::room::CabinetGeometry;

        constexpr double K_PI = 3.14159265358979323846;

        /// @brief Holds the thickness of a panel, in metres.
        constexpr double K_WALL = 0.018;

        /// @brief Holds the frame's and the surround's radius against the cone's.
        constexpr double K_FRAME = 1.236, K_SURROUND = 1.10;

        /// @brief Holds the magnet's radius and a speaker's depth against the cone's radius.
        constexpr double K_MAGNET = 0.62, K_DEPTH = 1.05;

        /// @brief Counts the points a disc is drawn with.
        constexpr std::size_t K_DISC_POINTS = 28;

        /// @brief Holds a place seen from a cabinet: before its baffle, to its left and up from the
        /// baffle's middle, in metres.
        struct Spot
        {
                double before;
                double left;
                double up;
        };

        /// @brief Turns a cabinet's own directions into the room's.
        class Frame
        {
            public:
                explicit Frame(const SushiDSP::Room::Pose& pose)
                    : middle_{pose.position.x, pose.position.y, pose.position.z},
                      cosine_(std::cos(pose.yaw_rad)), sine_(std::sin(pose.yaw_rad))
                {
                }

                /// @brief Returns a direction.
                Point3 toward(const Spot& way) const noexcept
                {
                    return {way.before * cosine_ - way.left * sine_,
                            way.before * sine_ + way.left * cosine_, way.up};
                }

                /// @brief Returns a point.
                Point3 at(const Spot& spot) const noexcept
                {
                    const Point3 way = toward(spot);
                    return {middle_.x + way.x, middle_.y + way.y, middle_.z + way.z};
                }

            private:
                Point3 middle_;
                double cosine_;
                double sine_;
        };

        constexpr Spot K_FORWARD{1.0, 0.0, 0.0};
        constexpr Spot K_BACKWARD{-1.0, 0.0, 0.0};

        /// @brief Builds a flat shape from its corners.
        DecalPiece plate(const Frame& frame, const std::array<Spot, 4>& corners, const Spot& facing,
                         Color color, bool lit = false)
        {
            DecalPiece piece{{}, frame.toward(facing), color, lit};
            for (const Spot& corner : corners)
            {
                piece.corners.push_back(frame.at(corner));
            }
            return piece;
        }

        /// @brief Builds an upright rectangle that faces the way the baffle or the back does.
        DecalPiece upright(const Frame& frame, const Spot& middle, double width, double height,
                           const Spot& facing, Color color, bool lit = false)
        {
            const double w = 0.5 * width;
            const double h = 0.5 * height;
            return plate(frame,
                         {{{middle.before, middle.left - w, middle.up - h},
                           {middle.before, middle.left + w, middle.up - h},
                           {middle.before, middle.left + w, middle.up + h},
                           {middle.before, middle.left - w, middle.up + h}}},
                         facing, color, lit);
        }

        /// @brief Returns the edge of an upright disc.
        std::vector<Point3> circle(const Frame& frame, const Spot& middle, double radius)
        {
            std::vector<Point3> edge;
            edge.reserve(K_DISC_POINTS);
            for (std::size_t point = 0; point < K_DISC_POINTS; ++point)
            {
                const double angle =
                    2.0 * K_PI * static_cast<double>(point) / static_cast<double>(K_DISC_POINTS);
                edge.push_back(frame.at({middle.before, middle.left + radius * std::cos(angle),
                                         middle.up + radius * std::sin(angle)}));
            }
            return edge;
        }

        /// @brief Builds an upright disc.
        DecalPiece disc(const Frame& frame, const Spot& middle, double radius, const Spot& facing,
                        Color color)
        {
            return DecalPiece{circle(frame, middle, radius), frame.toward(facing), color};
        }

        /// @brief Returns a covering a little lighter, so that a black one keeps its shape.
        Color covering(const PanelSkin& dress)
        {
            return mix(dress.body, rgba(255, 255, 255), 0.08f);
        }

        /// @brief Draws a cabinet part by part, from what lies behind to what covers it.
        class CabinetBuilder
        {
            public:
                CabinetBuilder(const SushiDSP::Room::SourcePlacement& source,
                               const PanelSkin& dress, std::vector<ScenePiece>& pieces)
                    : box_(source.cabinet), frame_(source.pose), dress_(dress), pieces_(pieces),
                      half_width_(0.5 * box_.baffle_width_m), half_height_(0.5 * box_.height_m)
                {
                }

                CabinetBuilder(const CabinetBuilder&) = delete;
                CabinetBuilder& operator=(const CabinetBuilder&) = delete;

                /// @brief Adds what an open back lets one see: the dark box and the magnets.
                void add_inside()
                {
                    pieces_.push_back(upright(frame_, {-box_.depth_m, 0.0, 0.0},
                                              box_.baffle_width_m, box_.height_m, K_BACKWARD,
                                              rgba(18, 18, 20)));
                    const double reach = std::min(K_DEPTH * box_.cone_radius_m, 0.9 * box_.depth_m);
                    for (std::uint32_t driver = 0; driver < box_.driver_count(); ++driver)
                    {
                        const double left = box_.driver_left_m(driver);
                        const double up = box_.driver_up_m(driver);
                        pieces_.push_back(disc(frame_, {-0.1 * reach, left, up},
                                               K_FRAME * box_.cone_radius_m, K_BACKWARD,
                                               rgba(74, 74, 78)));
                        pieces_.push_back(disc(frame_, {-0.4 * reach, left, up},
                                               0.9 * box_.cone_radius_m, K_BACKWARD,
                                               rgba(42, 42, 44)));
                        add_magnet(left, up, reach);
                    }
                }

                /// @brief Adds the back: whole, or as the boards over and under its opening.
                void add_back()
                {
                    const Color wood = mix(covering(dress_), rgba(255, 255, 255), 0.05f);
                    const double inner_height = box_.height_m - 2.0 * K_WALL;
                    const double open = box_.back_opening * inner_height;
                    const double board = 0.5 * (box_.height_m - open);
                    const double away = half_height_ - 0.5 * board;
                    const double side = half_width_ - 0.5 * K_WALL;
                    const double back = -box_.depth_m;
                    for (const double way : {-1.0, 1.0})
                    {
                        pieces_.push_back(upright(frame_, {back, 0.0, way * away},
                                                  box_.baffle_width_m, board, K_BACKWARD, wood,
                                                  true));
                        pieces_.push_back(upright(frame_, {back, way * side, 0.0}, K_WALL,
                                                  box_.height_m, K_BACKWARD, wood, true));
                    }
                    if (box_.back_opening <= 0.0)
                    {
                        // The seam shows that a closed back is a board of its own.
                        constexpr double K_INSET = 0.05, K_SEAM = 0.006;
                        const double width = box_.baffle_width_m - K_INSET;
                        const double height = box_.height_m - K_INSET;
                        pieces_.push_back(upright(frame_, {back, 0.0, 0.0}, width, height,
                                                  K_BACKWARD, rgba(8, 8, 10)));
                        pieces_.push_back(upright(frame_, {back, 0.0, 0.0}, width - K_SEAM,
                                                  height - K_SEAM, K_BACKWARD, wood, true));
                    }
                    if (board > 0.12)
                    {
                        constexpr double K_PLATE_WIDTH = 0.12, K_PLATE_HEIGHT = 0.06;
                        pieces_.push_back(upright(frame_, {back, 0.0, -away}, K_PLATE_WIDTH,
                                                  K_PLATE_HEIGHT, K_BACKWARD, dress_.plate_bottom));
                    }
                }

                /// @brief Adds the sides with their handles, the top and the bottom.
                void add_shell()
                {
                    constexpr double K_HANDLE_LENGTH = 0.15, K_HANDLE_HEIGHT = 0.05;
                    const double d = box_.depth_m;
                    const double w = half_width_;
                    const double h = half_height_;
                    const Color cover = covering(dress_);
                    for (const double way : {-1.0, 1.0})
                    {
                        const Spot aside{0.0, way, 0.0};
                        const double s = way * w;
                        pieces_.push_back(
                            plate(frame_, {{{0.0, s, -h}, {-d, s, -h}, {-d, s, h}, {0.0, s, h}}},
                                  aside, cover, true));
                        const double near = -0.5 * (d - K_HANDLE_LENGTH);
                        const double far = -0.5 * (d + K_HANDLE_LENGTH);
                        const double low = 0.25 * h;
                        const double high = low + K_HANDLE_HEIGHT;
                        pieces_.push_back(plate(
                            frame_,
                            {{{near, s, low}, {far, s, low}, {far, s, high}, {near, s, high}}},
                            aside, rgba(10, 10, 12)));
                        const double t = way * h;
                        pieces_.push_back(
                            plate(frame_, {{{0.0, -w, t}, {0.0, w, t}, {-d, w, t}, {-d, -w, t}}},
                                  {0.0, 0.0, way}, cover, true));
                    }
                }

                /// @brief Adds the front with the cloth over the speakers.
                void add_cloth()
                {
                    add_front(dress_.plate_bottom, mix(dress_.cloth, rgba(255, 255, 255), 0.05f));
                    for (std::uint32_t driver = 0; driver < box_.driver_count(); ++driver)
                    {
                        const Spot middle = middle_of(driver);
                        pieces_.push_back(
                            disc(frame_, middle, box_.cone_radius_m, K_FORWARD, rgba(0, 0, 0, 74)));
                        pieces_.push_back(disc(frame_, middle, 0.32 * box_.cone_radius_m, K_FORWARD,
                                               rgba(0, 0, 0, 90)));
                    }
                    constexpr double K_BADGE_WIDTH = 0.13, K_BADGE_HEIGHT = 0.026;
                    pieces_.push_back(upright(frame_, {0.0, 0.0, 0.065 - half_height_},
                                              K_BADGE_WIDTH, K_BADGE_HEIGHT, K_FORWARD,
                                              dress_.plate_top));
                }

                /// @brief Adds the front without its cloth: the baffle and the speakers.
                void add_speakers(const CabinetDetail& detail)
                {
                    add_front(dress_.plate_bottom, rgba(30, 30, 32));
                    for (std::uint32_t driver = 0; driver < box_.driver_count(); ++driver)
                    {
                        const bool lit = detail.lit == std::size_t{driver};
                        add_cone(driver, lit ? detail.mark : rgba(96, 96, 98));
                    }
                }

                /// @brief Adds the head of the amplifier on the top.
                void add_head(const PanelSkin& head)
                {
                    constexpr double K_HEAD_WIDTH = 0.62;
                    constexpr double K_HEAD_HEIGHT = 0.25;
                    const double depth = 0.75 * box_.depth_m;
                    const double front = 0.5 * (depth - box_.depth_m);
                    const double middle = half_height_ + 0.5 * K_HEAD_HEIGHT;
                    const Point3 centre = frame_.at({-0.5 * box_.depth_m, 0.0, middle});
                    const Point3 forward = frame_.toward(K_FORWARD);
                    pieces_.push_back(
                        BoxPiece{oriented_box(centre, std::atan2(forward.y, forward.x), depth,
                                              K_HEAD_WIDTH, K_HEAD_HEIGHT),
                                 covering(head)});
                    pieces_.push_back(upright(frame_, {front, 0.0, middle + 0.05},
                                              K_HEAD_WIDTH - 0.05, 0.10, K_FORWARD, head.cloth));
                    pieces_.push_back(upright(frame_, {front, 0.0, middle - 0.06},
                                              K_HEAD_WIDTH - 0.05, 0.08, K_FORWARD,
                                              head.plate_top));
                }

            private:
                /// @brief Returns the middle of a speaker on the baffle.
                Spot middle_of(std::uint32_t driver) const
                {
                    return {0.0, box_.driver_left_m(driver), box_.driver_up_m(driver)};
                }

                /// @brief Adds the front's edge, its piping and the plane inside it.
                void add_front(Color piping, Color plane)
                {
                    pieces_.push_back(upright(frame_, {0.0, 0.0, 0.0}, box_.baffle_width_m,
                                              box_.height_m, K_FORWARD, covering(dress_), true));
                    pieces_.push_back(upright(frame_, {0.0, 0.0, 0.0}, box_.baffle_width_m - 0.05,
                                              box_.height_m - 0.05, K_FORWARD, piping));
                    pieces_.push_back(upright(frame_, {0.0, 0.0, 0.0}, box_.baffle_width_m - 0.06,
                                              box_.height_m - 0.06, K_FORWARD, plane));
                }

                /// @brief Adds a magnet, a stack of discs that comes toward whoever looks in.
                void add_magnet(double left, double up, double reach)
                {
                    constexpr int K_DISCS = 6;
                    for (int step = 0; step <= K_DISCS; ++step)
                    {
                        const double at = 0.72 + 0.28 * static_cast<double>(step) / K_DISCS;
                        const bool outer = step == K_DISCS;
                        pieces_.push_back(disc(frame_, {-at * reach, left, up},
                                               K_MAGNET * box_.cone_radius_m, K_BACKWARD,
                                               outer ? rgba(118, 118, 120) : rgba(56, 56, 58)));
                    }
                    pieces_.push_back(disc(frame_, {-reach, left, up},
                                           0.5 * K_MAGNET * box_.cone_radius_m, K_BACKWARD,
                                           rgba(28, 28, 30)));
                }

                /// @brief Adds a speaker: its frame, its surround and the cone that sinks to the
                /// dust cap.
                void add_cone(std::uint32_t driver, Color frame)
                {
                    constexpr int K_STEPS = 7;
                    constexpr double K_SINK = 0.35;
                    constexpr double K_CAP = 0.34;
                    const double radius = box_.cone_radius_m;
                    const Spot middle = middle_of(driver);
                    pieces_.push_back(disc(frame_, middle, K_FRAME * radius, K_FORWARD, frame));
                    pieces_.push_back(
                        disc(frame_, middle, 1.17 * radius, K_FORWARD, rgba(56, 56, 58)));
                    pieces_.push_back(
                        disc(frame_, middle, K_SURROUND * radius, K_FORWARD, rgba(20, 20, 22)));
                    for (int step = 0; step <= K_STEPS; ++step)
                    {
                        const double inward = static_cast<double>(step) / K_STEPS;
                        const double size = 1.0 - (1.0 - K_CAP) * inward;
                        pieces_.push_back(disc(
                            frame_, {-K_SINK * radius * inward, middle.left, middle.up},
                            size * radius, K_FORWARD,
                            mix(rgba(80, 78, 76), rgba(32, 31, 30), static_cast<float>(inward))));
                    }
                    for (const double part : {1.0, 0.6})
                    {
                        const auto shine = static_cast<float>(1.0 - part);
                        pieces_.push_back(disc(frame_,
                                               {-(K_SINK - 0.12) * radius, middle.left, middle.up},
                                               part * K_CAP * radius, K_FORWARD,
                                               mix(rgba(62, 61, 60), rgba(146, 145, 144), shine)));
                    }
                }

                const CabinetGeometry& box_;
                Frame frame_;
                const PanelSkin& dress_;
                std::vector<ScenePiece>& pieces_;
                double half_width_;
                double half_height_;
        };
    } // namespace

    SceneObject cabinet_object(const SushiDSP::Room::SourcePlacement& source,
                               const PanelSkin& dress, const CabinetDetail& detail)
    {
        SceneObject object;
        object.anchor = Frame(source.pose).at({-0.5 * source.cabinet.depth_m, 0.0, 0.0});
        object.ordered = true;
        CabinetBuilder builder(source, dress, object.pieces);
        // The faces of a box never cover each other, so only what lies inside must come first.
        if (source.cabinet.back_opening > 0.0)
        {
            builder.add_inside();
        }
        builder.add_back();
        builder.add_shell();
        if (detail.cloth)
        {
            builder.add_cloth();
        }
        else
        {
            builder.add_speakers(detail);
        }
        if (detail.head.has_value())
        {
            builder.add_head(*detail.head);
        }
        return object;
    }

    std::vector<Point3> speaker_rim(const SushiDSP::Room::SourcePlacement& source,
                                    std::size_t speaker)
    {
        const CabinetGeometry& box = source.cabinet;
        const auto driver = static_cast<std::uint32_t>(speaker);
        return circle(Frame(source.pose), {0.0, box.driver_left_m(driver), box.driver_up_m(driver)},
                      K_FRAME * box.cone_radius_m);
    }

    SushiDSP::Room::SourcePlacement standing_cabinet(const CabinetGeometry& geometry)
    {
        constexpr double K_INTO_THE_LIGHT_RAD = -2.0;
        return {0, {{0.0, 0.0, 0.5 * geometry.height_m}, K_INTO_THE_LIGHT_RAD}, geometry};
    }
} // namespace ui
