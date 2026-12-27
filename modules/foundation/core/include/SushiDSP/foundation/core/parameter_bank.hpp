/**************************************************************************/
/* parameter_bank.hpp                                                     */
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
 * @file parameter_bank.hpp
 * @brief Defines the smoothed store behind a node whose parameters are plain values.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/core/README.md
 */

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>

#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/foundation/core/parameter_table.hpp>

namespace SushiDSP
{
    /// @brief Holds every parameter of a node in descriptor order: a target the threads write and
    /// a smoothed value the audio thread reads. Switches and choices do not smooth.
    template <std::size_t K_COUNT> class ParameterBank
    {
        public:
            /// @brief Starts every parameter at its descriptor's default.
            explicit ParameterBank(const std::array<ParameterDescriptor, K_COUNT>& descriptors)
                : descriptors_(descriptors)
            {
                for (std::size_t index = 0; index < K_COUNT; ++index)
                {
                    targets_[index] = descriptors_[index].default_value;
                }
                values_ = targets_;
            }

            /// @brief Derives the smoothing and settles every value. Control thread only.
            /// @param sample_rate The rate advance() counts frames at, in hertz.
            /// @param time_constant_ms The time a step takes to reach 63 %.
            void prepare(double sample_rate, double time_constant_ms)
            {
                frames_per_time_constant_ = sample_rate * time_constant_ms * 1.0e-3;
                values_ = targets_;
            }

            /// @brief Stores one target, held inside its descriptor's range. Audio-thread safe.
            /// @param index Index into the descriptors; out of range is ignored.
            void set(std::size_t index, float value)
            {
                if (index < K_COUNT)
                {
                    targets_[index] =
                        std::clamp(value, descriptors_[index].min, descriptors_[index].max);
                }
            }

            /// @brief Returns one target, in its descriptor's units.
            [[nodiscard]] float target(std::size_t index) const
            {
                return targets_[index];
            }

            /// @brief Moves every value toward its target by @p frames. Audio thread.
            void advance(std::uint32_t frames)
            {
                const float step = static_cast<float>(
                    1.0 - std::exp(-static_cast<double>(frames) / frames_per_time_constant_));
                for (std::size_t index = 0; index < K_COUNT; ++index)
                {
                    const ParamKind kind = descriptors_[index].kind;
                    const float distance = targets_[index] - values_[index];
                    const bool jumps = kind == ParamKind::Boolean || kind == ParamKind::Choice ||
                                       std::fabs(distance) < K_SETTLED_DISTANCE;
                    values_[index] = jumps ? targets_[index] : values_[index] + distance * step;
                }
            }

            /// @brief Returns the smoothed values, contiguous, in descriptor order.
            [[nodiscard]] const float* values() const
            {
                return values_.data();
            }

        private:
            /// @brief The distance under which a value lands on its target.
            static constexpr float K_SETTLED_DISTANCE = 1.0e-5f;

            /// @brief The parameters' ranges and kinds.
            std::array<ParameterDescriptor, K_COUNT> descriptors_;

            /// @brief What the parameters were last set to.
            std::array<float, K_COUNT> targets_{};

            /// @brief What the audio thread hears.
            std::array<float, K_COUNT> values_{};

            /// @brief The smoothing's time constant in frames; prepare() sets it.
            double frames_per_time_constant_ = 1.0;
    };

    /// @brief Builds the ParameterTable of a node that keeps every parameter in a ParameterBank.
    /// @tparam Node A type whose parameter_bank() returns its bank, const and not.
    template <typename Node, std::size_t K_COUNT> class BankedParameters
    {
        public:
            /// @brief Returns one row per descriptor, each reading and writing the bank.
            static ParameterTable<Node, K_COUNT>
            table(const std::array<ParameterDescriptor, K_COUNT>& descriptors)
            {
                return ParameterTable<Node, K_COUNT>(
                    rows(descriptors, std::make_index_sequence<K_COUNT>{}));
            }

        private:
            /// @brief Writes one parameter of a node.
            template <std::size_t K_INDEX> static void write(Node& node, float value)
            {
                node.parameter_bank().set(K_INDEX, value);
            }

            /// @brief Reads one parameter of a node.
            template <std::size_t K_INDEX> static float read(const Node& node)
            {
                return node.parameter_bank().target(K_INDEX);
            }

            /// @brief Pairs every descriptor with its two accessors.
            template <std::size_t... K_INDICES>
            static std::array<ParameterBinding<Node>, K_COUNT>
            rows(const std::array<ParameterDescriptor, K_COUNT>& descriptors,
                 std::index_sequence<K_INDICES...>)
            {
                return {ParameterBinding<Node>{descriptors[K_INDICES], &write<K_INDICES>,
                                               &read<K_INDICES>}...};
            }
    };
} // namespace SushiDSP
