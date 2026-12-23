/**************************************************************************/
/* test_switched_off.cpp                                                  */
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
 * @file test_switched_off.cpp
 * @brief Tests what a rig plays and computes while one of its slots is switched off.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "rig_controller.hpp"
#include "applications/host_gui/rig_products.hpp"

namespace
{
    using SlotId = RigController::SlotId;

    constexpr std::uint32_t K_BLOCK = 64;
    const SushiDSP::PrepareInfo K_INFO{48000.0, K_BLOCK, 2};

    /// @brief Holds the blocks after which a gate of 5 ms and a strip of 20 ms stand still: 340 ms.
    constexpr int K_SETTLED_BLOCKS = 255;

    /// @brief Holds a rig of two channels on one bus: a pedal through the first strip, and the
    /// input through the second.
    struct TwoChannelRig
    {
            RigController rig;  ///< Holds the rig.
            SlotId pedal = 0;   ///< Holds the pedal only the first channel hears.
            SlotId first = 0;   ///< Holds the first channel's strip.
            SlotId second = 0;  ///< Holds the second channel's strip.
            SlotId bus = 0;     ///< Holds the bus, the first channel on input 0.

            /// @param catalogue The catalogue the rig is built on.
            explicit TwoChannelRig(const SushiDSP::NodeCatalogue& catalogue)
                : rig(K_INFO, {}, catalogue)
            {
                pedal = rig.add_node("sushidsp.tubedreamer", false);
                first = rig.add_node("sushidsp.channel_strip", false);
                second = rig.add_node("sushidsp.channel_strip", false);
                bus = rig.add_node("sushidsp.bus", false);
                rig.connect(pedal, first, false);
                rig.connect(first, bus, false);
                rig.connect(second, bus, false);
                rig.set_parameter(second, "pan", 0.4f);
                rig.publish();
            }

            /// @brief Renders a tone and returns the last block, left before right.
            std::vector<float> play()
            {
                std::vector<float> input(K_BLOCK);
                std::vector<float> out(2 * K_BLOCK, 9.0f);
                const float* inputs[2] = {input.data(), input.data()};
                float* outputs[2] = {out.data(), out.data() + K_BLOCK};
                for (int block = 0; block < K_SETTLED_BLOCKS; ++block)
                {
                    for (std::uint32_t frame = 0; frame < K_BLOCK; ++frame)
                    {
                        const double at = static_cast<double>(block) * K_BLOCK + frame;
                        input[frame] = static_cast<float>(0.2 * std::sin(0.05 * at));
                    }
                    SushiDSP::ProcessContext context{outputs, inputs, K_BLOCK, 0.0};
                    rig.graph_slot().acquire_for_audio_thread()->process(context);
                }
                return out;
            }
    };

    /// @brief Returns the largest magnitude of a signal.
    float peak_of(const std::vector<float>& signal)
    {
        float peak = 0.0f;
        for (const float sample : signal)
        {
            peak = std::max(peak, std::fabs(sample));
        }
        return peak;
    }

    /// @brief Holds the catalogue of the rigs.
    class Small_RigControllerSwitchedOff : public TestSupport::RigProducts
    {
    };
} // namespace

TEST_F(Small_RigControllerSwitchedOff, AChannelThatIsOffHasNoNodeAndNorHasWhatOnlyItHears)
{
    TwoChannelRig built(catalogue());

    built.rig.set_switched_off(built.first, true);

    EXPECT_TRUE(built.rig.nodes_of(built.first).empty());
    EXPECT_TRUE(built.rig.nodes_of(built.pedal).empty());
    EXPECT_EQ(built.rig.nodes_of(built.second).size(), 1u);
    EXPECT_EQ(built.rig.slot_order().size(), 4u);
}

TEST_F(Small_RigControllerSwitchedOff, AChannelThatIsOffSoundsAsItsMuteDoes)
{
    TwoChannelRig muted(catalogue());
    muted.rig.set_parameter(muted.bus, "mute_0", 1.0f);
    TwoChannelRig off(catalogue());
    off.rig.set_switched_off(off.first, true);

    const std::vector<float> heard = off.play();

    EXPECT_EQ(heard, muted.play());
    EXPECT_GT(peak_of(heard), 0.01f);
}

TEST_F(Small_RigControllerSwitchedOff, AMuteOnTheBusStaysWithItsChannel)
{
    TwoChannelRig built(catalogue());
    built.rig.set_parameter(built.bus, "mute_0", 1.0f);

    built.rig.set_switched_off(built.first, true);

    EXPECT_GT(peak_of(built.play()), 0.01f);
}

TEST_F(Small_RigControllerSwitchedOff, ARigWithEveryChannelOffIsSilent)
{
    TwoChannelRig built(catalogue());

    built.rig.set_switched_off(built.first, true);
    built.rig.set_switched_off(built.second, true);

    EXPECT_EQ(built.play(), std::vector<float>(2 * K_BLOCK, 0.0f));
}

TEST_F(Small_RigControllerSwitchedOff, AChannelSwitchedOnAgainSoundsAsBefore)
{
    TwoChannelRig untouched(catalogue());
    TwoChannelRig built(catalogue());
    built.rig.set_switched_off(built.first, true);

    built.rig.set_switched_off(built.first, false);

    EXPECT_FALSE(built.rig.is_switched_off(built.first));
    EXPECT_EQ(built.play(), untouched.play());
}

TEST_F(Small_RigControllerSwitchedOff, APresetKeepsWhichChannelIsOff)
{
    TwoChannelRig built(catalogue());
    built.rig.set_switched_off(built.first, true);
    RigController loaded = rig(K_INFO);

    loaded.load_rig_from_json(built.rig.save_rig_to_json());

    const std::vector<SlotId> order = loaded.slot_order();
    ASSERT_EQ(order.size(), 4u);
    EXPECT_EQ(std::count_if(order.begin(), order.end(),
                            [&loaded](SlotId slot)
                            {
                                return loaded.is_switched_off(slot);
                            }),
              1);
    EXPECT_EQ(loaded.active_graph()->nodes().size(), built.rig.active_graph()->nodes().size());
}

TEST_F(Small_RigControllerSwitchedOff, ASlotThatIsNotLiveIsNeverOff)
{
    TwoChannelRig built(catalogue());

    built.rig.set_switched_off(99, true);

    EXPECT_FALSE(built.rig.is_switched_off(99));
}
