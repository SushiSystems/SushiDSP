/**************************************************************************/
/* wasm_program.cpp                                                       */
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
 * @file wasm_program.cpp
 * @brief Implements a program that is a WebAssembly module.
 * @author Mustafa Garip
 */

#include "wasm_program.hpp"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <string>
#include <utility>

#include <SushiDSP/session/gear_runtime/program_abi.hpp>

#include "program_instance.hpp"

namespace SushiDSP
{
    namespace
    {
        /// @brief Holds the size of the block a program renders in.
        constexpr std::size_t K_BLOCK_BYTES = ProgramAbi::K_BLOCK_SAMPLES * sizeof(float);

        /// @brief A copy that was prepared and plays.
        class PlayingProgram final : public RunningProgram
        {
            public:
                /// @param block Lies in the memory of @p program, which grows no more.
                PlayingProgram(std::unique_ptr<ProgramInstance> program, std::uint8_t* block)
                    : program_(std::move(program)), block_(block)
                {
                }

                void set_knob(std::size_t index, float value) noexcept override
                {
                    ProgramValues values{};
                    values[0].i32 = static_cast<std::int32_t>(index);
                    values[1].f32 = value;
                    program_->allow(K_PLAYING_EPOCHS);
                    call(ProgramFunction::SetKnob, values);
                }

                bool process(const float* input, float* output,
                             std::uint32_t samples) noexcept override
                {
                    constexpr std::uint32_t K_MOST = ProgramAbi::K_BLOCK_SAMPLES;
                    program_->allow(K_PLAYING_EPOCHS);
                    for (std::uint32_t done = 0; done < samples && runs_; done += K_MOST)
                    {
                        const std::uint32_t part = std::min(samples - done, K_MOST);
                        std::memcpy(block_, input + done, part * sizeof(float));
                        ProgramValues values{};
                        values[0].i32 = static_cast<std::int32_t>(part);
                        call(ProgramFunction::Process, values);
                        std::memcpy(output + done, block_, part * sizeof(float));
                    }
                    return runs_;
                }

                void reset() noexcept override
                {
                    ProgramValues values{};
                    program_->allow(K_PLAYING_EPOCHS);
                    call(ProgramFunction::Reset, values);
                }

            private:
                /// @brief Calls a function and notes whether the program still runs.
                void call(ProgramFunction function, ProgramValues& values) noexcept
                {
                    runs_ = runs_ && program_->call(function, values);
                }

                std::unique_ptr<ProgramInstance> program_;
                std::uint8_t* block_;
                bool runs_ = true;
        };
    } // namespace

    WasmProgram::WasmProgram(std::shared_ptr<const ProgramModule> module, ProgramDescription told)
        : module_(std::move(module)), told_(std::move(told))
    {
    }

    const std::vector<ProgramKnob>& WasmProgram::knobs() const
    {
        return told_.knobs;
    }

    std::uint32_t WasmProgram::oversampling() const
    {
        return told_.oversampling;
    }

    std::unique_ptr<RunningProgram> WasmProgram::start(double sample_rate, std::uint32_t) const
    {
        std::string reason;
        std::unique_ptr<ProgramInstance> program = ProgramInstance::start(module_, reason);
        ProgramValues values{};
        values[0].f64 = sample_rate;
        if (program == nullptr)
        {
            return nullptr;
        }
        program->allow(K_PREPARING_EPOCHS);
        if (!program->call(ProgramFunction::Prepare, values) || values[0].i32 == 0)
        {
            return nullptr;
        }
        std::uint8_t* block =
            program->memory_at(static_cast<std::uint32_t>(values[0].i32), K_BLOCK_BYTES);
        if (block == nullptr)
        {
            return nullptr;
        }
        program->forbid_growth();
        return std::make_unique<PlayingProgram>(std::move(program), block);
    }
} // namespace SushiDSP
