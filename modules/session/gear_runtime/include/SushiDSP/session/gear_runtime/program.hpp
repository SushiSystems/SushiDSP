/**************************************************************************/
/* program.hpp                                                            */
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
 * @file program.hpp
 * @brief Declares what a person includes to write a pedal, an amplifier or a part of one.
 * @author Mustafa Garip
 */

#pragma once

#include <SushiDSP/session/gear_runtime/program_abi.hpp>
#include <SushiDSP/session/gear_runtime/program_filters.hpp>
#include <SushiDSP/session/gear_runtime/program_math.hpp>

namespace SushiDSP::Programs
{
    /// @brief One knob. In a stock amplifier a knob whose id is on the panel follows the panel's.
    struct Knob
    {
            const char* id;    ///< Names it, in snake_case.
            const char* label; ///< Holds what a person reads.
            const char* unit;  ///< Holds the unit, or "".
            float lowest;      ///< Holds the left end.
            float highest;     ///< Holds the right end.
            float start;       ///< Holds where it stands at first.
    };

    /// @brief Marks the operator new that builds an object where another one stood.
    struct InPlace
    {
    };
} // namespace SushiDSP::Programs

/// @brief Returns the place it is given; the compiler for WebAssembly brings no <new>.
inline void* operator new(decltype(sizeof(0)), void* place, SushiDSP::Programs::InPlace) noexcept
{
    return place;
}

namespace SushiDSP::Programs
{
    /// @brief Puts a class behind the functions SushiDSP calls. SUSHIDSP_PROGRAM() uses it.
    /// @tparam Program Has K_KNOBS, an array of Knob; K_OVERSAMPLING, which is 1, 4 or 8;
    /// prepare(double sample_rate); set_knob(int, float); and float process(float).
    template <typename Program> class Runner
    {
        public:
            /// @brief Counts the knobs.
            static constexpr int K_KNOB_COUNT =
                static_cast<int>(sizeof(Program::K_KNOBS) / sizeof(Knob));

            static_assert(K_KNOB_COUNT <= ProgramAbi::K_MOST_KNOBS, "A program has too many knobs");
            static_assert(Program::K_OVERSAMPLING == 1 || Program::K_OVERSAMPLING == 4 ||
                              Program::K_OVERSAMPLING == 8,
                          "K_OVERSAMPLING is 1, 4 or 8");

            /// @brief Builds the program anew at a rate, with every knob at its start.
            /// @return The block process() works on.
            float* prepare(double sample_rate)
            {
                sample_rate_ = sample_rate;
                for (int knob = 0; knob < K_KNOB_COUNT; ++knob)
                {
                    knobs_[knob] = Program::K_KNOBS[knob].start;
                }
                reset();
                return block_;
            }

            /// @brief Moves a knob.
            void set_knob(int knob, float value)
            {
                knobs_[knob] = value;
                program_.set_knob(knob, value);
            }

            /// @brief Runs the block in place.
            void process(int samples)
            {
                for (int sample = 0; sample < samples; ++sample)
                {
                    block_[sample] = program_.process(block_[sample]);
                }
            }

            /// @brief Forgets the sound and keeps the knobs.
            void reset()
            {
                // In place, since a program's delay lines may be larger than the stack.
                program_.~Program();
                ::new (&program_, InPlace()) Program();
                program_.prepare(sample_rate_);
                for (int knob = 0; knob < K_KNOB_COUNT; ++knob)
                {
                    program_.set_knob(knob, knobs_[knob]);
                }
            }

            /// @brief Returns one of a knob's texts.
            static const char* text(int knob, int field)
            {
                const Knob& row = Program::K_KNOBS[knob];
                return field == static_cast<int>(ProgramAbi::KnobText::Id)      ? row.id
                       : field == static_cast<int>(ProgramAbi::KnobText::Label) ? row.label
                                                                                : row.unit;
            }

            /// @brief Returns one of a knob's values.
            static float value(int knob, int field)
            {
                const Knob& row = Program::K_KNOBS[knob];
                return field == static_cast<int>(ProgramAbi::KnobValue::Lowest)    ? row.lowest
                       : field == static_cast<int>(ProgramAbi::KnobValue::Highest) ? row.highest
                                                                                   : row.start;
            }

        private:
            Program program_{};
            double sample_rate_ = 48000.0;
            float knobs_[K_KNOB_COUNT]{};
            float block_[ProgramAbi::K_BLOCK_SAMPLES]{};
    };
} // namespace SushiDSP::Programs

#if defined(__wasm__)
/// @brief Calls the constructors of the program's own globals; the linker provides it.
extern "C" void __wasm_call_ctors();

/// @brief Declares one function SushiDSP calls.
#define SUSHIDSP_EXPORT(name) extern "C" __attribute__((export_name(#name))) auto name

/// @brief Makes a class the program of this file. Written once, after the class.
#define SUSHIDSP_PROGRAM(Program)                                                                  \
    static SushiDSP::Programs::Runner<Program> sushidsp_runner;                                    \
    SUSHIDSP_EXPORT(sushidsp_abi)()->int                                                           \
    {                                                                                              \
        return SushiDSP::ProgramAbi::K_VERSION;                                                    \
    }                                                                                              \
    SUSHIDSP_EXPORT(sushidsp_oversampling)()->int                                                  \
    {                                                                                              \
        return Program::K_OVERSAMPLING;                                                            \
    }                                                                                              \
    SUSHIDSP_EXPORT(sushidsp_knob_count)()->int                                                    \
    {                                                                                              \
        return sushidsp_runner.K_KNOB_COUNT;                                                       \
    }                                                                                              \
    SUSHIDSP_EXPORT(sushidsp_knob_text)(int knob, int field)->const char*                          \
    {                                                                                              \
        return sushidsp_runner.text(knob, field);                                                  \
    }                                                                                              \
    SUSHIDSP_EXPORT(sushidsp_knob_value)(int knob, int field)->float                               \
    {                                                                                              \
        return sushidsp_runner.value(knob, field);                                                 \
    }                                                                                              \
    SUSHIDSP_EXPORT(sushidsp_prepare)(double sample_rate)->float*                                  \
    {                                                                                              \
        __wasm_call_ctors();                                                                       \
        return sushidsp_runner.prepare(sample_rate);                                               \
    }                                                                                              \
    SUSHIDSP_EXPORT(sushidsp_set_knob)(int knob, float value)->void                                \
    {                                                                                              \
        sushidsp_runner.set_knob(knob, value);                                                     \
    }                                                                                              \
    SUSHIDSP_EXPORT(sushidsp_process)(int samples)->void                                           \
    {                                                                                              \
        sushidsp_runner.process(samples);                                                          \
    }                                                                                              \
    SUSHIDSP_EXPORT(sushidsp_reset)()->void                                                        \
    {                                                                                              \
        sushidsp_runner.reset();                                                                   \
    }                                                                                              \
    static_assert(true, "SUSHIDSP_PROGRAM ends with a semicolon")
#else
/// @brief Declares nothing outside WebAssembly, where a test drives the class itself.
#define SUSHIDSP_PROGRAM(Program) static_assert(sizeof(Program) > 0, "The program is a class")
#endif
