/**************************************************************************/
/* speaker_feedback_loop.hpp                                              */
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
 * @file speaker_feedback_loop.hpp
 * @brief Declares the response a loudspeaker's impedance and the global feedback give a power amp.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <SushiDSP/foundation/circuits/networks/first_order_impedance.hpp>

namespace SushiDSP
{
    /// @brief How a loudspeaker's impedance rises over its nominal value.
    struct SpeakerImpedance
    {
            double resonance_hz;    ///< The cabinet's bass resonance.
            double resonance_ratio; ///< The impedance there over the nominal one.
            double resonance_q;     ///< How narrow the resonance is.
            double inductive_hz;    ///< Where the voice coil's inductance starts to raise it.
            double inductive_ratio; ///< The impedance far above that over the nominal one.
    };

    /// @brief The divider that brings the speaker tap back to the phase inverter.
    struct FeedbackDivider
    {
            FirstOrderImpedance series; ///< From the tap to the inverter's feedback node.
            FirstOrderImpedance shunt;  ///< From that node to ground, the presence leg included.
    };

    /// @brief Solves a pentode output stage's voltage into a loudspeaker with its feedback loop,
    /// the loop closed without delay: open, the speaker's impedance shapes the response; closed,
    /// the loop flattens it and follows the inverse of the divider.
    class SpeakerFeedbackLoop
    {
        public:
            /// @brief Builds the loop, open. Control thread only.
            /// @param sample_rate The rate process_sample() is called at, in hertz.
            /// @param forward_gain Volts at the tap per volt at the inverter, the loop open and the
            /// speaker at its nominal impedance.
            SpeakerFeedbackLoop(double sample_rate, const SpeakerImpedance& speaker,
                                double forward_gain);

            /// @brief Gives the loop its divider. Audio-thread safe.
            void set_divider(const FeedbackDivider& divider);

            /// @brief Closes or opens the feedback. Audio-thread safe.
            void set_closed(bool closed)
            {
                loop_gain_ = closed ? forward_gain_ : 0.0;
            }

            /// @brief Processes one sample; the gain is 1 at nominal impedance with the loop open.
            float process_sample(float input);

            /// @brief Clears the loop's state.
            void reset();

        private:
            /// @brief One transposed second-order section whose instantaneous gain is @c b0.
            struct Section
            {
                    double b0 = 1.0, b1 = 0.0, b2 = 0.0; ///< The feed-forward taps.
                    double a1 = 0.0, a2 = 0.0;           ///< The feedback taps.
                    double s1 = 0.0, s2 = 0.0;           ///< The state.

                    /// @brief Advances the state by one sample and returns the output.
                    double step(double input);

                    /// @brief Takes the bilinear transform of a ratio of polynomials in s, lowest
                    /// power first, and keeps the state.
                    void transform(double sample_rate, const double (&numerator)[3],
                                   const double (&denominator)[3]);
            };

            /// @brief The rate the sections are derived at.
            double sample_rate_;

            /// @brief Volts at the tap per volt at the inverter, and the value the loop runs with.
            double forward_gain_, loop_gain_ = 0.0;

            /// @brief The bass resonance, the voice coil's rise and the feedback divider.
            Section resonance_, inductance_, divider_;
    };
} // namespace SushiDSP
