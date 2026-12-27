/**************************************************************************/
/* test_amplifier_bench.cpp                                               */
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
 * @file test_amplifier_bench.cpp
 * @brief Tests what an amplifier gets for a socket with a program and for an empty one.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>

#include "support/in_memory_program.hpp"

namespace
{
    using SushiDSP::AmplifierBench;
    using SushiDSP::GearModification;
    using SushiDSP::PanelStage;

    constexpr float K_LOOP_VOLTS = 5.0f;

    /// @brief The stock channel, which writes twos.
    class StockChannel final : public PanelStage
    {
        public:
            explicit StockChannel(AmplifierBench&)
            {
            }

            std::uint32_t switch_positions(const SushiDSP::PanelValues&) const override
            {
                return 0;
            }

            void apply_switches(const SushiDSP::PanelValues&) override
            {
            }

            void apply_knobs(const SushiDSP::PanelValues&) override
            {
            }

            void process(const float*, float* output, std::uint32_t samples) override
            {
                std::fill_n(output, samples, 2.0f);
            }

            void reset() override
            {
            }

            void take_newton_tally(SushiDSP::NewtonRaphsonSolver::Tally&) noexcept override
            {
            }
    };

    /// @brief A network that keeps what it was built with.
    struct BuiltNetwork
    {
            BuiltNetwork(double sample_rate, const SushiDSP::CoupledDividerComponents& parts)
                : rate(sample_rate), coupling_farads(parts.coupling_farads)
            {
            }

            double rate;            ///< The rate.
            double coupling_farads; ///< The coupling capacitor.
    };

    /// @brief Opens a bench at 192 kHz without a panel.
    AmplifierBench bench_over(const GearModification& modification)
    {
        return AmplifierBench(modification, 192000.0, 8, {nullptr, 0}, K_LOOP_VOLTS);
    }

    /// @brief Returns what a stage makes of one sample of a half.
    float played(PanelStage& stage)
    {
        float sample = 0.5f;
        stage.process(&sample, &sample, 1);
        return sample;
    }

    /// @brief Lists the ids of the sockets an amplifier asked for.
    std::vector<std::string> sockets(const AmplifierBench& bench)
    {
        std::vector<std::string> ids;
        for (const SushiDSP::GearSocket& socket : bench.sockets())
        {
            ids.push_back(socket.id);
        }
        return ids;
    }
} // namespace

TEST(Small_AmplifierBench, AnEmptySocketGetsTheStockChannel)
{
    const GearModification stock;
    AmplifierBench bench = bench_over(stock);

    EXPECT_EQ(played(*bench.channel<StockChannel>("channel_1", "Channel 1")), 2.0f);
}

TEST(Small_AmplifierBench, AProgramInAChannelReachesTheLoopsVoltsAtItsFullScale)
{
    const GearModification written{{}, {{"channel_1", TestSupport::scaling_program(1.0f)}}};
    AmplifierBench bench = bench_over(written);

    EXPECT_FLOAT_EQ(played(*bench.channel<StockChannel>("channel_1", "Channel 1")),
                    0.5f * K_LOOP_VOLTS);
}

TEST(Small_AmplifierBench, AProgramForTheWholePreampIsItsOnlyChannel)
{
    const GearModification stock, written{{}, {{"preamp", TestSupport::scaling_program(1.0f)}}};
    AmplifierBench stock_bench = bench_over(stock), written_bench = bench_over(written);

    EXPECT_TRUE(stock_bench.whole_preamp().empty());
    EXPECT_EQ(written_bench.whole_preamp().size(), 1u);
}

TEST(Small_AmplifierBench, AProgramBehindTheLoopTakesThePlaceOfTheStockStage)
{
    const GearModification written{{}, {{"loop_return", TestSupport::scaling_program(3.0f)}}};
    AmplifierBench bench = bench_over(written);

    EXPECT_FLOAT_EQ(played(*bench.loop_return<StockChannel>().front()), 1.5f);
}

TEST(Small_AmplifierBench, TheInsertsAreTheirPrograms)
{
    const GearModification written{{}, {{"send", TestSupport::scaling_program(1.0f)}}};
    AmplifierBench bench = bench_over(written);
    const SushiDSP::AmplifierInserts inserts = bench.inserts();

    EXPECT_TRUE(inserts.send.is_filled());
    EXPECT_FALSE(inserts.input.is_filled());
    EXPECT_EQ(sockets(bench), (std::vector<std::string>{"input", "send", "power_amp", "output"}));
}

TEST(Small_AmplifierBench, ANetworkIsBuiltAtTheStagesRateWithThePersonsParts)
{
    const GearModification changed{{{"v1a.coupling_capacitor", 2.0f}}, {}};
    AmplifierBench bench = bench_over(changed);
    SushiDSP::CoupledDividerComponents drawn{};
    drawn.coupling_farads = 1.0e-9;

    const BuiltNetwork network = bench.build<BuiltNetwork>("V1A", drawn);

    EXPECT_EQ(network.rate, 192000.0);
    EXPECT_EQ(network.coupling_farads, 2.0e-9);
}
