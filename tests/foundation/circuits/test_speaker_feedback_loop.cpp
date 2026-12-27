/**************************************************************************/
/* test_speaker_feedback_loop.cpp                                         */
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
 * @file test_speaker_feedback_loop.cpp
 * @brief Tests the loudspeaker response inside a feedback loop.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <complex>

#include <SushiDSP/foundation/circuits/speaker_feedback_loop.hpp>

#include "impedances.hpp"
#include "sine_gain.hpp"

namespace
{
    constexpr double K_RATE = 96000.0;
    constexpr double K_FORWARD_GAIN = 20.0;

    /// @brief A load that is the same resistance at every frequency.
    constexpr SushiDSP::SpeakerImpedance K_FLAT{100.0, 1.0, 1.0, 1000.0, 1.0};

    /// @brief A cabinet whose impedance triples at 100 Hz and never rises again.
    constexpr SushiDSP::SpeakerImpedance K_RESONANT{100.0, 3.0, 1.5, 1000.0, 1.0};

    /// @brief 47 kilohms from the tap over 4.7 kilohms to ground.
    constexpr SushiDSP::FeedbackDivider K_DIVIDER{SushiDSP::FirstOrderImpedance::resistor(47000.0),
                                                  SushiDSP::FirstOrderImpedance::resistor(4700.0)};

    /// @brief Returns a loop with its divider set, open or closed.
    SushiDSP::SpeakerFeedbackLoop loop(const SushiDSP::SpeakerImpedance& speaker,
                                       const SushiDSP::FeedbackDivider& divider, bool closed)
    {
        SushiDSP::SpeakerFeedbackLoop made(K_RATE, speaker, K_FORWARD_GAIN);
        made.set_divider(divider);
        made.set_closed(closed);
        return made;
    }
} // namespace

TEST(Small_SpeakerFeedbackLoop, AnOpenLoopFollowsTheSpeakersImpedance)
{
    SushiDSP::SpeakerFeedbackLoop open = loop(K_RESONANT, K_DIVIDER, false);

    EXPECT_NEAR(TestSupport::sine_gain(open, K_RATE, 100.0, 0.2), 3.0, 1.0e-3);
}

TEST(Small_SpeakerFeedbackLoop, AClosedLoopDividesTheGainByOnePlusTheLoopGain)
{
    SushiDSP::SpeakerFeedbackLoop closed = loop(K_FLAT, K_DIVIDER, true);

    // 20 times the divider's 1 in 11.
    EXPECT_NEAR(TestSupport::sine_gain(closed, K_RATE, 1000.0, 0.01), 1.0 / (1.0 + 20.0 / 11.0),
                1.0e-5);
}

TEST(Small_SpeakerFeedbackLoop, AClosedLoopFlattensTheSpeakersResonance)
{
    SushiDSP::SpeakerFeedbackLoop closed = loop(K_RESONANT, K_DIVIDER, true);

    const double expected = 3.0 / (1.0 + 3.0 * 20.0 / 11.0);
    EXPECT_NEAR(TestSupport::sine_gain(closed, K_RATE, 100.0, 0.2), expected, 1.0e-3);
}

TEST(Small_SpeakerFeedbackLoop, APresenceLegLiftsTheTrebleByItsDivider)
{
    const SushiDSP::FirstOrderImpedance shunt =
        SushiDSP::FirstOrderImpedance::shunted(4700.0, 100.0e-9, 470.0);
    for (const double frequency : {100.0, 1000.0, 8000.0})
    {
        SushiDSP::SpeakerFeedbackLoop closed =
            loop(K_FLAT, {SushiDSP::FirstOrderImpedance::resistor(47000.0), shunt}, true);
        const TestSupport::LadderFrequency at(K_RATE, frequency);
        const std::complex<double> foot =
            TestSupport::beside(4700.0, 470.0 + at.capacitor(100.0e-9));
        const double expected = std::abs(1.0 / (1.0 + 20.0 * foot / (47000.0 + foot)));

        EXPECT_NEAR(TestSupport::sine_gain(closed, K_RATE, frequency, 0.05), expected, 1.0e-5)
            << frequency;
    }
}
