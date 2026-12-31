/**************************************************************************/
/* speaker_excursion.cpp                                                  */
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
 * @file speaker_excursion.cpp
 * @brief Implements the voice coil that leaves its gap.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/cabinet/speaker_excursion.hpp>

#include <algorithm>
#include <memory>

namespace SushiDSP
{
    namespace
    {
        /// @brief Holds what the motor keeps of its strength at the listed excursion.
        constexpr double K_MOTOR_LEFT = 0.70;

        /// @brief Holds what the suspension keeps of its give at the listed excursion.
        constexpr double K_GIVE_LEFT = 0.75;

        /// @brief Holds how far past the listed excursion the coil can go before it stops.
        constexpr double K_STOP = 5.0;
    } // namespace

    SpeakerExcursion::SpeakerExcursion(double sample_rate) : step_(1.0 / sample_rate)
    {
    }

    void SpeakerExcursion::publish(const std::optional<SpeakerMotion>& motion)
    {
        slot_.publish(std::make_unique<SpeakerMotion>(motion.value_or(SpeakerMotion{})));
    }

    void SpeakerExcursion::reclaim()
    {
        slot_.reclaim();
    }

    void SpeakerExcursion::process(const float* input, float* output, std::uint32_t frames) noexcept
    {
        const SpeakerMotion* const speaker = slot_.acquire_for_audio_thread();
        if (speaker == nullptr || speaker->volts <= 0.0)
        {
            reset();
            if (output != input)
            {
                std::copy_n(input, frames, output);
            }
            return;
        }
        const SpeakerMotion figures = *speaker;
        const double square = 1.0 / (figures.excursion_m * figures.excursion_m);
        const double weakening = (1.0 / K_MOTOR_LEFT - 1.0) * square;
        const double stiffening = (1.0 / K_GIVE_LEFT - 1.0) * square;
        const double stop = K_STOP * figures.excursion_m;
        const double volts_per_newton = figures.resistance_ohm / figures.motor_tm;
        const double scale = 1.0 / figures.volts;
        for (std::uint32_t i = 0; i < frames; ++i)
        {
            const double volts = static_cast<double>(input[i]) * figures.volts;
            const double out = displacement_ * displacement_;
            const double left = 1.0 / (1.0 + weakening * out);
            const double motor = figures.motor_tm * left;
            const double hardening = figures.stiffness * stiffening * out * displacement_;
            const double across_coil = volts - motor * speed_;
            const double linear =
                left * across_coil - volts_per_newton * hardening + figures.motor_tm * speed_;
            const double force = motor * across_coil / figures.resistance_ohm -
                                 figures.damping * speed_ - figures.stiffness * displacement_ -
                                 hardening;
            speed_ += force / figures.mass_kg * step_;
            displacement_ = std::clamp(displacement_ + speed_ * step_, -stop, stop);
            output[i] = static_cast<float>(linear * scale);
        }
    }

    void SpeakerExcursion::reset() noexcept
    {
        displacement_ = 0.0;
        speed_ = 0.0;
    }
} // namespace SushiDSP
