/**************************************************************************/
/* in_memory_program.hpp                                                  */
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
 * @file in_memory_program.hpp
 * @brief Declares a gear program whose body is a function of the test.
 * @author Mustafa Garip
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include <SushiDSP/foundation/core/gear_program.hpp>

namespace TestSupport
{
    /// @brief Renders a block in place under the knobs' values; false stands for breaking off.
    using ProgramBody =
        std::function<bool(const std::vector<float>& knobs, float* block, std::uint32_t samples)>;

    /// @brief A program that runs a function of the test.
    class InMemoryProgram final : public SushiDSP::GearProgram
    {
        public:
            /// @param oversampling What the program asks for.
            InMemoryProgram(std::vector<SushiDSP::ProgramKnob> knobs, ProgramBody body,
                            std::uint32_t oversampling = 1)
                : knobs_(std::move(knobs)), body_(std::move(body)), oversampling_(oversampling)
            {
            }

            const std::vector<SushiDSP::ProgramKnob>& knobs() const override
            {
                return knobs_;
            }

            std::uint32_t oversampling() const override
            {
                return oversampling_;
            }

            std::unique_ptr<SushiDSP::RunningProgram> start(double, std::uint32_t) const override
            {
                return std::make_unique<Copy>(knobs_.size(), body_);
            }

        private:
            /// @brief One running copy.
            class Copy final : public SushiDSP::RunningProgram
            {
                public:
                    Copy(std::size_t knobs, ProgramBody body)
                        : knobs_(knobs), body_(std::move(body))
                    {
                    }

                    void set_knob(std::size_t index, float value) noexcept override
                    {
                        knobs_[index] = value;
                    }

                    bool process(const float* input, float* output,
                                 std::uint32_t samples) noexcept override
                    {
                        if (input != output)
                        {
                            std::copy_n(input, samples, output);
                        }
                        return body_(knobs_, output, samples);
                    }

                    void reset() noexcept override
                    {
                    }

                private:
                    std::vector<float> knobs_;
                    ProgramBody body_;
            };

            std::vector<SushiDSP::ProgramKnob> knobs_;
            ProgramBody body_;
            std::uint32_t oversampling_;
    };

    /// @brief Returns a program without knobs that multiplies its input.
    inline std::shared_ptr<const SushiDSP::GearProgram> scaling_program(float gain,
                                                                        std::uint32_t rate = 1)
    {
        return std::make_shared<InMemoryProgram>(
            std::vector<SushiDSP::ProgramKnob>{},
            [gain](const std::vector<float>&, float* block, std::uint32_t samples)
            {
                std::transform(block, block + samples, block,
                               [gain](float sample)
                               {
                                   return sample * gain;
                               });
                return true;
            },
            rate);
    }

    /// @brief Returns a program that writes its one knob's value.
    inline std::shared_ptr<const SushiDSP::GearProgram> knob_program(SushiDSP::ProgramKnob knob)
    {
        return std::make_shared<InMemoryProgram>(
            std::vector<SushiDSP::ProgramKnob>{std::move(knob)},
            [](const std::vector<float>& knobs, float* block, std::uint32_t samples)
            {
                std::fill_n(block, samples, knobs[0]);
                return true;
            });
    }

    /// @brief Returns a program that writes a value everywhere and says whether it broke off.
    inline std::shared_ptr<const SushiDSP::GearProgram> writing_program(float value, bool goes_on)
    {
        return std::make_shared<InMemoryProgram>(
            std::vector<SushiDSP::ProgramKnob>{},
            [value, goes_on](const std::vector<float>&, float* block, std::uint32_t samples)
            {
                std::fill_n(block, samples, value);
                return goes_on;
            });
    }
} // namespace TestSupport
