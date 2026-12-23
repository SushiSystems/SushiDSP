/**************************************************************************/
/* program_eq.cpp                                                         */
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
 * @file program_eq.cpp
 * @brief Implements the program equalizer.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/program_eq/program_eq.hpp>

#include <algorithm>
#include <memory>
#include <stdexcept>

#include <SushiDSP/foundation/core/calibration.hpp>
#include <SushiDSP/foundation/log/log.hpp>
#include <SushiDSP/nodes/program_eq/program_eq_log_category.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Holds the time constant of every control, in milliseconds.
        constexpr float K_SMOOTHING_MS = 20.0f;

        /// @brief Holds how long the unit fades from one place of its switches to the next.
        constexpr double K_FADE_SECONDS = 0.02;

        /// @brief Holds the range of the output control, in decibels.
        constexpr float K_OUTPUT_RANGE_DB = 24.0f;

        /// @brief Name the places of the switches, in order.
        constexpr const char* K_LOW_NAMES[] = {"20 Hz", "30 Hz", "60 Hz", "100 Hz"};
        constexpr const char* K_HIGH_NAMES[] = {"3 kHz",  "4 kHz",  "5 kHz", "8 kHz",
                                                "10 kHz", "12 kHz", "16 kHz"};
        constexpr const char* K_HIGH_CUT_NAMES[] = {"5 kHz", "10 kHz", "20 kHz"};

        /// @brief Returns the place a switch's value means.
        std::size_t place_of(float value, std::size_t count)
        {
            const float last = static_cast<float>(count - 1);
            return static_cast<std::size_t>(std::clamp(value, 0.0f, last) + 0.5f);
        }

        /// @brief Makes the unit for the registry.
        std::unique_ptr<AudioNode> make_program_eq(const PrepareInfo&)
        {
            return std::make_unique<ProgramEq>();
        }
    } // namespace

    ProgramEq::ProgramEq()
    {
        turns_[kTurnBandwidth].snap(0.5f);
    }

    program_eq::Switches ProgramEq::wanted() const noexcept
    {
        return {place_of(low_.load(std::memory_order_relaxed), program_eq::K_LOW_HZ.size()),
                place_of(high_.load(std::memory_order_relaxed), program_eq::K_HIGH_HZ.size()),
                place_of(high_cut_.load(std::memory_order_relaxed),
                         program_eq::K_HIGH_CUT_HZ.size())};
    }

    program_eq::Knobs ProgramEq::advance(std::uint32_t samples)
    {
        std::array<double, kTurnCount> turns{};
        for (std::size_t index = 0; index < kTurnCount; ++index)
        {
            turns[index] = static_cast<double>(turns_[index].skip(samples));
        }
        return {turns[kTurnLowBoost], turns[kTurnLowCut], turns[kTurnHighBoost],
                turns[kTurnBandwidth], turns[kTurnHighCut]};
    }

    void ProgramEq::prepare(const PrepareInfo& info)
    {
        sample_rate_ = info.sample_rate;
        for (SmoothedParameter& turn : turns_)
        {
            turn.prepare(sample_rate_, K_SMOOTHING_MS);
            turn.snap(turn.target());
        }
        output_gain_.prepare(sample_rate_, K_SMOOTHING_MS);
        output_gain_.snap(output_gain_.target());
        fade_length_ = std::max(1u, static_cast<std::uint32_t>(K_FADE_SECONDS * sample_rate_));
        fade_left_ = 0;
        standing_ = wanted();
        ready_ = networks_[playing_].prepare(standing_, advance(0), sample_rate_);
        if (!ready_)
        {
            SD_LOG_ERROR(K_PROGRAM_EQ_LOG_CATEGORY,
                         "ProgramEq could not derive its network at {} Hz; prepare() throws and "
                         "the node stays unprepared",
                         sample_rate_);
            throw std::runtime_error("ProgramEq::prepare: the nodal system has no solution");
        }
    }

    void ProgramEq::follow_switches(const program_eq::Knobs& knobs)
    {
        const program_eq::Switches switches = wanted();
        if (fade_left_ > 0 || switches == standing_)
        {
            return;
        }
        const std::size_t next = 1 - playing_;
        if (networks_[next].prepare(switches, knobs, sample_rate_))
        {
            playing_ = next;
            fade_left_ = fade_length_;
        }
        standing_ = switches;
    }

    void ProgramEq::process(ProcessContext& context)
    {
        const float* input = context.inputs[0];
        float* output = context.outputs[0];
        if (!ready_)
        {
            std::copy(input, input + context.frames, output);
            return;
        }
        const program_eq::Knobs knobs = advance(context.frames);
        follow_switches(knobs);
        program_eq::Network& present = networks_[playing_];
        program_eq::Network& leaving = networks_[1 - playing_];
        present.turn(knobs);
        for (std::uint32_t frame = 0; frame < context.frames; ++frame)
        {
            const double sample = static_cast<double>(input[frame]);
            double shaped = present.process_sample(sample);
            if (fade_left_ > 0)
            {
                const double left =
                    static_cast<double>(fade_left_) / static_cast<double>(fade_length_);
                shaped += left * (leaving.process_sample(sample) - shaped);
                --fade_left_;
            }
            output[frame] = static_cast<float>(shaped) * output_gain_.next();
        }
    }

    PortLayout ProgramEq::ports() const
    {
        return {1, 1};
    }

    void ProgramEq::reset()
    {
        for (program_eq::Network& network : networks_)
        {
            network.reset();
        }
        fade_left_ = 0;
    }

    std::uint32_t ProgramEq::latency_samples() const
    {
        return 0;
    }

    const char* ProgramEq::type_id() const
    {
        return "sushidsp.program_eq";
    }

    template <ProgramEq::Turn turn>
    ParameterBinding<ProgramEq> ProgramEq::turn_row(const char* id, const char* label, float start)
    {
        return {{id, label, 0.0f, 1.0f, start, ParamKind::Linear, ""},
                [](ProgramEq& unit, float value)
                {
                    unit.turns_[turn].set_target(std::clamp(value, 0.0f, 1.0f));
                },
                [](const ProgramEq& unit)
                {
                    return unit.turns_[turn].target();
                }};
    }

    const ParameterTable<ProgramEq, 9>& ProgramEq::parameters()
    {
        static const ParameterTable<ProgramEq, 9> table{{{
            turn_row<kTurnLowBoost>("low_boost", "Low Boost", 0.0f),
            turn_row<kTurnLowCut>("low_cut", "Low Cut", 0.0f),
            {{"low_frequency", "Low Freq", 0.0f, 3.0f, 2.0f, ParamKind::Choice, "", K_LOW_NAMES},
             [](ProgramEq& unit, float value)
             {
                 unit.low_.store(value, std::memory_order_relaxed);
             },
             [](const ProgramEq& unit)
             {
                 return unit.low_.load(std::memory_order_relaxed);
             }},
            turn_row<kTurnHighBoost>("high_boost", "High Boost", 0.0f),
            turn_row<kTurnBandwidth>("bandwidth", "Bandwidth", 0.5f),
            {{"high_frequency", "High Freq", 0.0f, 6.0f, 2.0f, ParamKind::Choice, "",
              K_HIGH_NAMES},
             [](ProgramEq& unit, float value)
             {
                 unit.high_.store(value, std::memory_order_relaxed);
             },
             [](const ProgramEq& unit)
             {
                 return unit.high_.load(std::memory_order_relaxed);
             }},
            turn_row<kTurnHighCut>("high_cut", "High Cut", 0.0f),
            {{"high_cut_frequency", "Cut Freq", 0.0f, 2.0f, 1.0f, ParamKind::Choice, "",
              K_HIGH_CUT_NAMES},
             [](ProgramEq& unit, float value)
             {
                 unit.high_cut_.store(value, std::memory_order_relaxed);
             },
             [](const ProgramEq& unit)
             {
                 return unit.high_cut_.load(std::memory_order_relaxed);
             }},
            {{"output", "Output", -K_OUTPUT_RANGE_DB, K_OUTPUT_RANGE_DB, 0.0f, ParamKind::Decibel,
              "dB"},
             [](ProgramEq& unit, float value)
             {
                 unit.output_db_ = std::clamp(value, -K_OUTPUT_RANGE_DB, K_OUTPUT_RANGE_DB);
                 unit.output_gain_.set_target(decibels_to_gain(unit.output_db_));
             },
             [](const ProgramEq& unit)
             {
                 return unit.output_db_;
             }},
        }}};
        return table;
    }

    float ProgramEq::get_parameter(const char* id) const
    {
        return parameters().read(*this, id);
    }

    void ProgramEq::set_parameter_for_control_thread(const char* id, float value)
    {
        parameters().write(*this, id, value);
    }

    void ProgramEq::set_parameter_for_audio_thread(std::uint16_t index, float value)
    {
        parameters().write(*this, index, value);
    }

    const NodeDescriptor& program_eq_descriptor()
    {
        static const NodeDescriptor descriptor{"sushidsp.program_eq",
                                               "Program EQ",
                                               ProgramEq::parameters().descriptors(),
                                               ProgramEq::parameters().count(),
                                               PortLayout{1, 1},
                                               &make_program_eq};
        return descriptor;
    }
} // namespace SushiDSP
