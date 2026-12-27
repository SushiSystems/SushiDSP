/**************************************************************************/
/* test_biased_triode_stage.cpp                                           */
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
 * @file test_biased_triode_stage.cpp
 * @brief Tests the 12AX7 stage built from its resistors and its cathode bypass.
 * @author Mustafa Garip & Sushi Systems
 */

#include <complex>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>

#include "../impedances.hpp"
#include "../sine_gain.hpp"

namespace
{
    /// @brief High enough that the stage's antialiasing average costs under 0.1 % at 2 kHz.
    constexpr double K_RATE = 384000.0;

    /// @brief 100 kilohms and 1.5 kilohms under 300 V.
    constexpr SushiDSP::TriodeCircuit K_CIRCUIT{300.0, 100.0e3, 1500.0, 0.0};

    /// @brief A bypass whose corner is 100 times under the 2 kHz of the tests.
    constexpr SushiDSP::CathodeBypass K_LARGE_BYPASS{10.0e-6, 0.0};

    /// @brief Returns a stage driven through 1 kilohm.
    SushiDSP::BiasedTriodeStage stage_with(const SushiDSP::CathodeBypass& bypass)
    {
        return SushiDSP::BiasedTriodeStage(K_RATE, {K_CIRCUIT, bypass, 1000.0});
    }

    /// @brief Returns the gain the tube has with one impedance under its cathode.
    double tube_gain(double cathode_ohms)
    {
        return SushiDSP::solve_triode_transfer(
                   K_CIRCUIT, SushiDSP::solve_triode_operating_point(K_CIRCUIT), cathode_ohms)
            .gain;
    }

    /// @brief Returns a stage's gain for a millivolt at 2 kHz.
    double small_signal_gain(SushiDSP::BiasedTriodeStage& stage)
    {
        return TestSupport::sine_gain(stage, K_RATE, 2000.0, 0.05, 1.0e-3);
    }
} // namespace

TEST(Small_BiasedTriodeStage, ABypassedStageHasTheGainOfAGroundedCathode)
{
    SushiDSP::BiasedTriodeStage stage = stage_with(K_LARGE_BYPASS);

    EXPECT_NEAR(small_signal_gain(stage) / tube_gain(0.0), 1.0, 2.0e-3);
}

TEST(Small_BiasedTriodeStage, ABareCathodeTakesItsResistorsShareOfTheGain)
{
    SushiDSP::BiasedTriodeStage stage = stage_with({});

    EXPECT_NEAR(small_signal_gain(stage) / tube_gain(1500.0), 1.0, 2.0e-3);
}

TEST(Small_BiasedTriodeStage, RemovingTheBypassLeavesTheGainOfABareCathode)
{
    SushiDSP::BiasedTriodeStage stage = stage_with(K_LARGE_BYPASS);

    stage.set_bypass({});

    EXPECT_NEAR(small_signal_gain(stage) / tube_gain(1500.0), 1.0, 2.0e-3);
}

TEST(Small_BiasedTriodeStage, TheGridPresentsItsMillerCapacitance)
{
    // 1.6 pF to the cathode, 10 pF of wiring and 1.7 pF to a plate that moves the other way.
    const double expected = (1.6 + 10.0 + 1.7 * (1.0 + tube_gain(0.0))) * 1.0e-12;

    EXPECT_NEAR(stage_with(K_LARGE_BYPASS).input_capacitance_farads() / expected, 1.0, 1.0e-6);
}

TEST(Small_BiasedTriodeStage, ThePlateDrivesItsLoadThroughItsResistorBesideTheTube)
{
    const SushiDSP::BiasedTriodeStage stage = stage_with(K_LARGE_BYPASS);
    const double tube = stage.operating_point().plate_resistance_ohms;

    EXPECT_NEAR(stage.output_impedance().ohms_above_corner(), 100.0e3 * tube / (100.0e3 + tube),
                1.0e-6);
}

TEST(Small_BiasedTriodeStage, APartlyBypassedCathodeRaisesThePlatesImpedanceUnderItsCorner)
{
    // The tube is ra + (mu + 1) Zk behind its plate resistor, and Zk is Rk beside the capacitor.
    constexpr SushiDSP::CathodeBypass K_LEAN{0.47e-6, 0.0};
    const TestSupport::LadderFrequency at(K_RATE, 200.0);
    const SushiDSP::BiasedTriodeStage stage = stage_with(K_LEAN);
    const SushiDSP::TriodeOperatingPoint& point = stage.operating_point();
    const std::complex<double> cathode = TestSupport::beside(1500.0, at.capacitor(0.47e-6));
    const std::complex<double> expected = TestSupport::beside(
        100.0e3, point.plate_resistance_ohms + (point.amplification_factor + 1.0) * cathode);

    EXPECT_NEAR(std::abs(at.first_order(stage.output_impedance()) / expected - 1.0), 0.0, 1.0e-9);
}

TEST(Small_BiasedTriodeStage, ALoadOnThePlateLowersTheGridsMillerCapacitance)
{
    const SushiDSP::BiasedTriodeStage stage(K_RATE, {K_CIRCUIT, K_LARGE_BYPASS, 1000.0, 50.0e3});
    SushiDSP::TriodeCircuit loaded = K_CIRCUIT;
    loaded.driven_load_ohms = 50.0e3;
    const double gain = SushiDSP::solve_triode_transfer(loaded, stage.operating_point(), 0.0).gain;
    const double expected = (1.6 + 10.0 + 1.7 * (1.0 + gain)) * 1.0e-12;

    EXPECT_NEAR(stage.input_capacitance_farads() / expected, 1.0, 1.0e-6);
}

TEST(Small_BiasedTriodeStage, ABareCathodeCarriesPartOfAGridToCathodeCapacitor)
{
    // The cathode moves by i Zk where the plate moves by i RL, so the capacitor sees what is left.
    const SushiDSP::BiasedTriodeStage stage = stage_with(K_LARGE_BYPASS);
    constexpr SushiDSP::CathodeBypass K_BARE{};
    const double gain =
        SushiDSP::solve_triode_transfer(K_CIRCUIT, stage.operating_point(), 1500.0).gain;
    const double added =
        stage.input_capacitance_farads(K_BARE, 120.0e-12) - stage.input_capacitance_farads(K_BARE);

    EXPECT_NEAR(added / (120.0e-12 * (1.0 - gain * 1500.0 / 100.0e3)), 1.0, 1.0e-9);
}

TEST(Small_BiasedTriodeStage, ResetMakesTheNextSampleTheFirstOne)
{
    SushiDSP::BiasedTriodeStage driven = stage_with(K_LARGE_BYPASS);
    SushiDSP::BiasedTriodeStage fresh = stage_with(K_LARGE_BYPASS);
    small_signal_gain(driven);

    driven.reset();

    // Both stages run the same operations from the same state, so the outputs are the same float.
    EXPECT_EQ(driven.process_sample(0.2f), fresh.process_sample(0.2f));
}
