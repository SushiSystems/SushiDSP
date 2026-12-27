/**************************************************************************/
/* run_rate.cpp                                                           */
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
 * @file run_rate.cpp
 * @brief Implements the rates blank gear runs at.
 * @author Mustafa Garip
 */

#include "run_rate.hpp"

#include <algorithm>

#include <SushiDSP/foundation/math/oversampler.hpp>

namespace SushiDSP::BlankGearParts
{
    namespace
    {
        /// @brief Runs at the host's rate.
        class HostRate final : public RunRate
        {
            public:
                const float* raise(const float* input, std::uint32_t) override
                {
                    return input;
                }

                void lower(const float* raised, std::uint32_t frames, float* output) override
                {
                    std::copy_n(raised, frames, output);
                }

                std::uint32_t factor() const noexcept override
                {
                    return 1;
                }

                std::uint32_t latency_samples() const override
                {
                    return 0;
                }

                void reset() override
                {
                }
        };

        /// @brief Runs at a multiple of the host's rate.
        template <typename Oversampler, std::uint32_t K_FACTOR>
        class RaisedRate final : public RunRate
        {
            public:
                explicit RaisedRate(std::uint32_t max_block) : oversampler_(max_block)
                {
                }

                const float* raise(const float* input, std::uint32_t frames) override
                {
                    return oversampler_.upsample(input, frames);
                }

                void lower(const float* raised, std::uint32_t frames, float* output) override
                {
                    oversampler_.downsample(raised, frames * K_FACTOR, output);
                }

                std::uint32_t factor() const noexcept override
                {
                    return K_FACTOR;
                }

                std::uint32_t latency_samples() const override
                {
                    return oversampler_.latency_samples();
                }

                void reset() override
                {
                    oversampler_.reset();
                }

            private:
                Oversampler oversampler_;
        };
    } // namespace

    std::unique_ptr<RunRate> make_run_rate(std::uint32_t wanted, std::uint32_t max_block)
    {
        if (wanted <= 1)
        {
            return std::make_unique<HostRate>();
        }
        if (wanted <= 4)
        {
            return std::make_unique<RaisedRate<Oversampler4x, 4>>(max_block);
        }
        return std::make_unique<RaisedRate<Oversampler8x, 8>>(max_block);
    }
} // namespace SushiDSP::BlankGearParts
