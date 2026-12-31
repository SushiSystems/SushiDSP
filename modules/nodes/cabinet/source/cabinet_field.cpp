/**************************************************************************/
/* cabinet_field.cpp                                                      */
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
 * @file cabinet_field.cpp
 * @brief Implements what a microphone hears of a moving cabinet.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/cabinet/cabinet_field.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

#include <SushiDSP/foundation/math/fft.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_acoustics.hpp>
#include <SushiDSP/nodes/cabinet/sphere_diffraction.hpp>

namespace SushiDSP
{
    namespace
    {
        using Complex = std::complex<double>;
        using Acoustics::K_PI;

        /// @brief Counts the points a ring is heard from.
        constexpr std::size_t K_RING_POINTS = 16;

        /// @brief Counts the points along each side of a patch, and all of them.
        constexpr std::size_t K_PATCH_SIDE = 4;
        constexpr std::size_t K_PATCH_POINTS = K_PATCH_SIDE * K_PATCH_SIDE;

        /// @brief Holds where a computed response starts to fall and where it ends, in hertz.
        constexpr double K_FALL_HZ = 16000.0, K_END_HZ = 20000.0;

        /// @brief Holds a point or a direction: to the left, up and to the front.
        struct Vector
        {
                double left;
                double up;
                double front;
        };

        /// @brief Holds one way from a source to the microphone.
        struct Way
        {
                double length;
                Vector arrival; ///< Holds the direction the sound travels in at its end.
        };

        /// @brief Holds the microphone in the cabinet's space.
        struct Listener
        {
                Vector place;
                Vector aim;      ///< Holds the direction it points in.
                double height;   ///< Holds the way from the face it stands before.
                double side;     ///< Holds 1 in front of the cabinet and -1 behind it.
                double pressure; ///< Holds how much of the capsule reacts to pressure alone.
        };

        /// @brief Holds the outside of a box.
        struct Box
        {
                double half_width;
                double half_height;
                double depth;
        };

        /// @brief Holds one part that moves air, as the microphone hears it.
        struct Heard
        {
                double length;
                double angle;    ///< Holds its angle on the sphere that stands for the box.
                double pressure; ///< Holds what the capsule takes of its pressure.
                double nearness; ///< Holds what it takes on top per wavelength of distance.
        };

        /// @brief Puts a microphone into the cabinet's space.
        Listener listener_of(const CabinetBuild& build, const ComputedMicrophone& microphone)
        {
            const SpeakerPlace place = speaker_place(build, microphone.speaker);
            const double outward = place.left_m < 0.0 ? -1.0 : 1.0;
            const double height = 0.001 * static_cast<double>(microphone.distance_mm);
            const double angle = static_cast<double>(microphone.angle_deg) * K_PI / 180.0;
            Listener listener;
            listener.side = microphone.behind ? -1.0 : 1.0;
            listener.height = height;
            listener.place = {
                place.left_m + outward * 0.001 * static_cast<double>(microphone.offset_mm),
                place.up_m,
                microphone.behind ? -static_cast<double>(build.depth_m) - height : height};
            listener.aim = {-outward * std::sin(angle), 0.0, -listener.side * std::cos(angle)};
            listener.pressure = microphone.capsule == CapsuleKind::Pressure   ? 1.0
                                : microphone.capsule == CapsuleKind::Cardioid ? 0.5
                                                                              : 0.0;
            return listener;
        }

        /// @brief Returns the straight way between two points.
        Way straight(const Vector& from, const Vector& to)
        {
            const Vector step{to.left - from.left, to.up - from.up, to.front - from.front};
            const double length =
                std::sqrt(step.left * step.left + step.up * step.up + step.front * step.front);
            return {length, {step.left / length, step.up / length, step.front / length}};
        }

        /// @brief Returns the shortest way from one face over a side panel to the other face.
        Way around(const Box& box, const Vector& from, const Listener& listener)
        {
            // Laid flat, the panel makes the way over it a straight line.
            const auto over = [&](double half, double start, double end, double drift)
            {
                const double panel = half - start + box.depth;
                const double last = std::hypot(half - end, listener.height);
                return std::array<double, 3>{std::hypot(panel + last, drift), panel, last};
            };
            Way best{0.0, {}};
            for (const double sign : {1.0, -1.0})
            {
                for (const bool upward : {false, true})
                {
                    const double half = upward ? box.half_height : box.half_width;
                    const double start = sign * (upward ? from.up : from.left);
                    const double end = sign * (upward ? listener.place.up : listener.place.left);
                    const double drift =
                        upward ? listener.place.left - from.left : listener.place.up - from.up;
                    const auto [length, panel, last] = over(half, start, end, drift);
                    if (best.length > 0.0 && best.length <= length)
                    {
                        continue;
                    }
                    const double along = drift * last / (panel + last);
                    const double norm = std::hypot(last, along);
                    const double inward = sign * (end - half) / norm;
                    best.length = length;
                    best.arrival = {upward ? along / norm : inward, upward ? inward : along / norm,
                                    listener.side * listener.height / norm};
                }
            }
            return best;
        }

        /// @brief Returns how the capsule hears one way.
        Heard heard_over(const Way& way, const Listener& listener, const SphereDiffraction& sphere)
        {
            const double towards =
                -(way.arrival.left * listener.aim.left + way.arrival.up * listener.aim.up +
                  way.arrival.front * listener.aim.front);
            const double gradient = (1.0 - listener.pressure) * towards;
            return {way.length, sphere.angle_for(way.length), listener.pressure + gradient,
                    gradient};
        }

        /// @brief Adds up what a group of points sends for a flow of one, shared among them.
        Complex transfer(const Heard* first, std::size_t count, double hz,
                         const std::vector<Complex>& gains)
        {
            const double speed = 2.0 * K_PI * hz;
            const double wavenumber = speed / Acoustics::K_SOUND_SPEED;
            Complex sum = 0.0;
            for (std::size_t point = 0; point < count; ++point)
            {
                const Heard& heard = first[point];
                const double turns = wavenumber * heard.length;
                // Sound close to its source moves air more than its pressure says.
                const Complex capsule(heard.pressure, -heard.nearness / turns);
                sum += std::polar(1.0 / heard.length, -turns) * capsule *
                       SphereDiffraction::gain_at(gains, heard.angle);
            }
            return sum * Complex(0.0, speed * Acoustics::K_AIR_DENSITY /
                                          (2.0 * K_PI * static_cast<double>(count)));
        }
    } // namespace

    double distance_to_speaker(const CabinetBuild& build, const ComputedMicrophone& microphone,
                               std::size_t speaker) noexcept
    {
        const Listener listener = listener_of(build, microphone);
        const SpeakerPlace place = speaker_place(build, speaker);
        const double front = microphone.behind ? -static_cast<double>(build.depth_m) : 0.0;
        return std::hypot(
            std::hypot(listener.place.left - place.left_m, listener.place.up - place.up_m),
            listener.place.front - front);
    }

    std::vector<Complex> hear_cabinet(const CabinetBuild& build, const CabinetMotion& motion,
                                      const ComputedMicrophone& microphone)
    {
        const Listener listener = listener_of(build, microphone);
        const Box box{0.5 * static_cast<double>(build.width_m),
                      0.5 * static_cast<double>(build.height_m),
                      static_cast<double>(build.depth_m)};
        const double volume = 4.0 * box.half_width * box.half_height * box.depth;
        const SphereDiffraction sphere(std::cbrt(3.0 * volume / (4.0 * K_PI)), listener.height);

        // The points of the rings come first, speaker by speaker, and then the patches.
        std::vector<Heard> points;
        for (const SpeakerFlow& speaker : motion.speakers)
        {
            for (const ConeRing& ring : speaker.rings)
            {
                for (std::size_t point = 0; point < K_RING_POINTS; ++point)
                {
                    const double turn = 2.0 * K_PI * (static_cast<double>(point) + 0.5) /
                                        static_cast<double>(K_RING_POINTS);
                    const Vector from{speaker.place.left_m + ring.radius_m * std::cos(turn),
                                      speaker.place.up_m + ring.radius_m * std::sin(turn),
                                      ring.front_m};
                    const Way way = listener.side > 0.0 ? straight(from, listener.place)
                                                        : around(box, from, listener);
                    points.push_back(heard_over(way, listener, sphere));
                }
            }
        }
        const std::size_t patches_from = points.size();
        for (const BackPatch& patch : motion.patches)
        {
            const auto along = [](double middle, double size, std::size_t step)
            {
                return middle + size * ((static_cast<double>(step) + 0.5) /
                                            static_cast<double>(K_PATCH_SIDE) -
                                        0.5);
            };
            for (std::size_t point = 0; point < K_PATCH_POINTS; ++point)
            {
                const Vector from{along(patch.left_m, patch.width_m, point % K_PATCH_SIDE),
                                  along(patch.up_m, patch.height_m, point / K_PATCH_SIDE),
                                  -box.depth};
                const Way way = listener.side < 0.0 ? straight(from, listener.place)
                                                    : around(box, from, listener);
                points.push_back(heard_over(way, listener, sphere));
            }
        }

        std::vector<Complex> spectrum;
        const std::vector<std::size_t>& bins = solved_bins();
        for (std::size_t place = 0; place < bins.size(); ++place)
        {
            const double hz = bin_frequency(bins[place]);
            const std::vector<Complex> gains = sphere.gains(hz);
            Complex sum = 0.0;
            const Heard* next = points.data();
            for (const SpeakerFlow& speaker : motion.speakers)
            {
                const std::size_t rings = speaker.rings.size();
                for (std::size_t ring = 0; ring < rings; ++ring)
                {
                    sum += speaker.flows[place * rings + ring] *
                           transfer(next, K_RING_POINTS, hz, gains);
                    next += K_RING_POINTS;
                }
            }
            const std::size_t patches = motion.patches.size();
            for (std::size_t patch = 0; patch < patches; ++patch)
            {
                sum += motion.patch_flows[place * patches + patch] *
                       transfer(&points[patches_from + patch * K_PATCH_POINTS], K_PATCH_POINTS, hz,
                                gains);
            }
            spectrum.push_back(sum);
        }
        return spectrum;
    }

    std::vector<float> response_of(const std::vector<Complex>& spectrum, double delay_s)
    {
        const std::vector<std::size_t>& bins = solved_bins();
        const auto turn = [delay_s](double bin)
        {
            return 2.0 * K_PI * bin * K_COMPUTED_RATE / static_cast<double>(K_COMPUTED_LENGTH) *
                   delay_s;
        };
        std::vector<Complex> still(spectrum.size());
        for (std::size_t place = 0; place < still.size(); ++place)
        {
            still[place] =
                spectrum[place] * std::polar(1.0, turn(static_cast<double>(bins[place])));
        }
        const auto slope = [&still, &bins](std::size_t place)
        {
            const std::size_t before = place > 0 ? place - 1 : place;
            const std::size_t after = std::min(place + 1, still.size() - 1);
            return (still[after] - still[before]) / static_cast<double>(bins[after] - bins[before]);
        };

        std::vector<float> real(K_COMPUTED_LENGTH, 0.0f);
        std::vector<float> imaginary(K_COMPUTED_LENGTH, 0.0f);
        for (std::size_t place = 0; place + 1 < still.size(); ++place)
        {
            const double width = static_cast<double>(bins[place + 1] - bins[place]);
            const Complex leaving = slope(place) * width;
            const Complex reaching = slope(place + 1) * width;
            for (std::size_t bin = bins[place]; bin < bins[place + 1]; ++bin)
            {
                const double t = static_cast<double>(bin - bins[place]) / width;
                const double rest = 1.0 - t;
                const Complex between =
                    still[place] * (rest * rest * (1.0 + 2.0 * t)) + leaving * (t * rest * rest) +
                    still[place + 1] * (t * t * (3.0 - 2.0 * t)) - reaching * (t * t * rest);
                const double past =
                    std::clamp((bin_frequency(bin) - K_FALL_HZ) / (K_END_HZ - K_FALL_HZ), 0.0, 1.0);
                const double kept = 0.5 + 0.5 * std::cos(K_PI * past);
                const Complex value = between * std::polar(kept, -turn(static_cast<double>(bin)));
                real[bin] = static_cast<float>(value.real());
                imaginary[bin] = static_cast<float>(value.imag());
                real[K_COMPUTED_LENGTH - bin] = real[bin];
                imaginary[K_COMPUTED_LENGTH - bin] = -imaginary[bin];
            }
        }
        std::vector<float> samples(K_COMPUTED_LENGTH);
        const Fft fft(static_cast<std::uint32_t>(K_COMPUTED_LENGTH));
        fft.inverse(real.data(), imaginary.data(), samples.data());
        return samples;
    }
} // namespace SushiDSP
