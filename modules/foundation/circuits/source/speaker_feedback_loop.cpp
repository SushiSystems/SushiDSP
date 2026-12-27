/**************************************************************************/
/* speaker_feedback_loop.cpp                                              */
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
 * @file speaker_feedback_loop.cpp
 * @brief Implements the delay-free solve of the speaker's impedance inside the feedback loop.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/foundation/circuits/speaker_feedback_loop.hpp>

#include <initializer_list>

namespace SushiDSP
{
    namespace
    {
        constexpr double K_TWO_PI = 6.283185307179586;
    } // namespace

    double SpeakerFeedbackLoop::Section::step(double input)
    {
        const double output = b0 * input + s1;
        s1 = b1 * input - a1 * output + s2;
        s2 = b2 * input - a2 * output;
        return output;
    }

    void SpeakerFeedbackLoop::Section::transform(double sample_rate, const double (&numerator)[3],
                                                 const double (&denominator)[3])
    {
        const double k = 2.0 * sample_rate;
        const double norm = 1.0 / (denominator[0] + denominator[1] * k + denominator[2] * k * k);
        b0 = (numerator[0] + numerator[1] * k + numerator[2] * k * k) * norm;
        b1 = 2.0 * (numerator[0] - numerator[2] * k * k) * norm;
        b2 = (numerator[0] - numerator[1] * k + numerator[2] * k * k) * norm;
        a1 = 2.0 * (denominator[0] - denominator[2] * k * k) * norm;
        a2 = (denominator[0] - denominator[1] * k + denominator[2] * k * k) * norm;
    }

    SpeakerFeedbackLoop::SpeakerFeedbackLoop(double sample_rate, const SpeakerImpedance& speaker,
                                             double forward_gain)
        : sample_rate_(sample_rate), forward_gain_(forward_gain)
    {
        const double period = 1.0 / (K_TWO_PI * speaker.resonance_hz);
        const double damping = period / speaker.resonance_q;
        resonance_.transform(sample_rate, {1.0, speaker.resonance_ratio * damping, period * period},
                             {1.0, damping, period * period});

        const double zero_seconds = 1.0 / (K_TWO_PI * speaker.inductive_hz);
        inductance_.transform(sample_rate, {1.0, zero_seconds, 0.0},
                              {1.0, zero_seconds / speaker.inductive_ratio, 0.0});
        set_divider({FirstOrderImpedance::resistor(1.0), FirstOrderImpedance::resistor(1.0)});
    }

    void SpeakerFeedbackLoop::set_divider(const FeedbackDivider& divider)
    {
        const FirstOrderImpedance& series = divider.series;
        const FirstOrderImpedance& shunt = divider.shunt;

        // Zshunt / (Zseries + Zshunt), both arms brought over one denominator.
        const double numerator[3] = {shunt.ohms,
                                     shunt.ohms * (shunt.zero_seconds + series.pole_seconds),
                                     shunt.ohms * shunt.zero_seconds * series.pole_seconds};
        const double denominator[3] = {
            series.ohms + numerator[0],
            series.ohms * (series.zero_seconds + shunt.pole_seconds) + numerator[1],
            series.ohms * series.zero_seconds * shunt.pole_seconds + numerator[2]};
        divider_.transform(sample_rate_, numerator, denominator);
    }

    float SpeakerFeedbackLoop::process_sample(float input)
    {
        // Each section is b0 x + s1 at this instant, so the closed loop is one linear equation.
        const double forward = inductance_.b0 * resonance_.b0;
        const double history = inductance_.b0 * resonance_.s1 + inductance_.s1;
        const double output = (forward * (input - loop_gain_ * divider_.s1) + history) /
                              (1.0 + forward * loop_gain_ * divider_.b0);

        const double returned = loop_gain_ * divider_.step(output);
        inductance_.step(resonance_.step(input - returned));
        return static_cast<float>(output);
    }

    void SpeakerFeedbackLoop::reset()
    {
        for (Section* section : {&resonance_, &inductance_, &divider_})
        {
            section->s1 = 0.0;
            section->s2 = 0.0;
        }
    }
} // namespace SushiDSP
