/**************************************************************************/
/* test_audio_engine.cpp                                                  */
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
 * @file test_audio_engine.cpp
 * @brief Checks what the engine carries between a device and the session it plays.
 * @author Mustafa Garip & Sushi Systems
 */

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/core/audio_device.hpp>
#include <SushiDSP/foundation/core/in_memory_audio_device.hpp>

#include "audio_engine.hpp"
#include "rig_controller.hpp"
#include "session.hpp"
#include "applications/host_gui/rig_steps.hpp"

namespace
{
    constexpr std::uint32_t K_FRAMES = 64;

    /// @brief Holds a level a float represents exactly.
    constexpr float K_LEVEL = 0.5f;

    /// @brief Builds a session that reads each take within the call that names it.
    std::unique_ptr<Session> make_session(const SushiDSP::PrepareInfo& info)
    {
        return std::make_unique<Session>(info);
    }

    /// @brief Holds an engine on a device in memory: two inputs, two outputs.
    class Small_AudioEngine : public ::testing::Test
    {
        protected:
            Small_AudioEngine()
                : engine_(
                      [this](const DeviceChoice&)
                      {
                          if (is_refusing_)
                          {
                              throw std::runtime_error("the driver is busy");
                          }
                          SushiDSP::DeviceFormat format;
                          format.sample_rate = sample_rate_;
                          format.block_size = K_FRAMES;
                          format.input_channels = 2;
                          format.output_channels = 2;
                          auto device = std::make_unique<SushiDSP::InMemoryAudioDevice>(format);
                          device_ = device.get();
                          return device;
                      },
                      make_session)
            {

            }

            /// @brief Connects the engine and feeds its first input a constant level.
            void connect()
            {
                std::string note;
                ASSERT_TRUE(engine_.connect(DeviceChoice(), note)) << note;
                device_->set_input_level(0, K_LEVEL);
            }

            double sample_rate_ = 48000.0;
            bool is_refusing_ = false;
            SushiDSP::InMemoryAudioDevice* device_ = nullptr;
            AudioEngine engine_;
    };
} // namespace

TEST(Small_AudioEngineRefused, ADeviceThatDoesNotOpenLeavesTheReasonAndNoSession)
{
    AudioEngine engine(
        [](const DeviceChoice&) -> std::unique_ptr<SushiDSP::AudioDevice>
        {
            throw std::runtime_error("the driver is busy");
        },
        make_session);
    std::string note;

    EXPECT_FALSE(engine.connect(DeviceChoice(), note));

    EXPECT_EQ(note, "the driver is busy");
    EXPECT_EQ(engine.session(), nullptr);
    EXPECT_EQ(engine.connections(), 0u);
}

TEST_F(Small_AudioEngine, ASessionRunsAtItsDevicesRate)
{
    sample_rate_ = 96000.0;

    connect();

    ASSERT_NE(engine_.session(), nullptr);
    EXPECT_EQ(engine_.session()->info().sample_rate, 96000.0);
    EXPECT_EQ(engine_.format().sample_rate, 96000.0);
}

TEST_F(Small_AudioEngine, TheRigCarriesOverToAnotherDevice)
{
    connect();
    TestSupport::append_slot(engine_.session()->selected_rig(), "sushidsp.tubedreamer");
    sample_rate_ = 44100.0;

    connect();

    const RigController& rig = engine_.session()->selected_rig();
    ASSERT_EQ(rig.slot_order().size(), 1u);
    EXPECT_EQ(rig.descriptor_id(rig.slot_order()[0]), "sushidsp.tubedreamer");
    EXPECT_EQ(engine_.session()->info().sample_rate, 44100.0);
    EXPECT_EQ(engine_.connections(), 2u);
}

TEST_F(Small_AudioEngine, AnEmptyRigPassesTheGuitarThrough)
{
    connect();

    device_->render(2);

    EXPECT_EQ(device_->output(0).back(), K_LEVEL);
    EXPECT_EQ(engine_.take_output_peak(), K_LEVEL);
}

TEST_F(Small_AudioEngine, TheInputLevelIsAppliedBeforeTheMeterAndTheTuner)
{
    connect();
    // 10^(-20 / 20) is a tenth.
    engine_.set_input_level_db(-20.0f);
    device_->render(1);
    engine_.take_input_peak();

    device_->render(1);

    std::vector<float> heard;
    engine_.input_tap().latest(heard);
    EXPECT_FLOAT_EQ(engine_.take_input_peak(), 0.1f * K_LEVEL);
    EXPECT_FLOAT_EQ(heard.back(), 0.1f * K_LEVEL);
}

TEST_F(Small_AudioEngine, AMutedOutputIsSilentAndComesBackAtItsLevel)
{
    connect();
    engine_.set_muted(true);
    device_->render(2);
    const float muted = device_->output(0).back();

    engine_.set_muted(false);
    device_->render(2);

    EXPECT_EQ(muted, 0.0f);
    EXPECT_FLOAT_EQ(device_->output(0).back(), K_LEVEL);
}

TEST_F(Small_AudioEngine, TheWorkOutlivesADeviceThatDoesNotOpen)
{
    connect();
    TestSupport::append_slot(engine_.session()->selected_rig(), "sushidsp.tubedreamer");
    is_refusing_ = true;
    std::string note;
    const bool connected = engine_.connect(DeviceChoice(), note);
    is_refusing_ = false;

    connect();

    EXPECT_FALSE(connected);
    EXPECT_EQ(engine_.session()->selected_rig().slot_order().size(), 1u);
}

TEST_F(Small_AudioEngine, ATakeIsMovedBackByBothBuffersAndTheHiddenDelay)
{
    connect();

    engine_.set_extra_latency(0.002);

    // Two buffers of 64 frames, and two milliseconds at 48 kHz.
    EXPECT_EQ(engine_.session()->timeline().recorder().input_latency(), 2u * K_FRAMES + 96u);
}
