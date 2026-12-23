/**************************************************************************/
/* test_asio_audio_device.cpp                                             */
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
 * @file test_asio_audio_device.cpp
 * @brief Tests how the ASIO device negotiates with a driver and serves its blocks.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/allocation_trap/allocation_trap.hpp>
#include <SushiDSP/foundation/device/asio_audio_device.hpp>

#include "in_memory_asio_driver.hpp"

namespace
{
    using SushiDSP::AsioAudioDevice;
    using SushiDSP::AsioSampleType;
    using SushiDSP::AsioStatus;
    using SushiDSP::test::AsioDriverSetup;
    using SushiDSP::test::InMemoryAsioDriver;

    /// @brief Holds the format most tests ask for, which the default driver can run.
    constexpr SushiDSP::DeviceFormat K_REQUESTED{48000.0, 256, 2, 2};

    /// @brief Holds a 32-bit integer sample at half of full scale.
    constexpr std::int32_t K_INT32_HALF_SCALE = 0x40000000;

    /// @brief Holds a device over a driver in memory, and that driver.
    struct Rig
    {
            /// @brief Opens a device of @p requested over a driver of @p setup.
            explicit Rig(AsioDriverSetup setup = {}, const SushiDSP::DeviceFormat& requested = K_REQUESTED)
            {
                auto owned = std::make_unique<InMemoryAsioDriver>(std::move(setup), journal);
                driver = owned.get();
                device = std::make_unique<AsioAudioDevice>(std::move(owned), requested);
            }

            std::vector<std::string> journal;        /**< What the driver went through. */
            InMemoryAsioDriver* driver = nullptr;    /**< The device's driver. */
            std::unique_ptr<AsioAudioDevice> device; /**< The device. */
    };

    /// @brief Copies the first input to both outputs.
    void pass_through(const float* const* inputs, float* const* outputs, std::uint32_t frames)
    {
        std::copy(inputs[0], inputs[0] + frames, outputs[0]);
        std::copy(inputs[0], inputs[0] + frames, outputs[1]);
    }

    /// @brief Returns a block of the requested length that holds @p value in every frame.
    std::vector<float> block_of(float value)
    {
        return std::vector<float>(K_REQUESTED.block_size, value);
    }

    /// @brief Holds one request for a block size and what must come of it.
    struct BlockSizeCase
    {
            const char* name;                 /**< The case's name. */
            SushiDSP::AsioBlockSizes accepted; /**< What the driver accepts. */
            std::uint32_t requested;          /**< The size asked for. */
            std::uint32_t expected;           /**< The size the device runs at. */
    };

    class Small_AsioAudioDeviceBlockSize : public ::testing::TestWithParam<BlockSizeCase>
    {

    };
} // namespace

TEST_P(Small_AsioAudioDeviceBlockSize, TheDeviceRunsTheRequestedSizeOrTheDriversPreferredOne)
{
    AsioDriverSetup setup;
    setup.block_sizes = GetParam().accepted;

    const Rig rig(setup, SushiDSP::DeviceFormat{48000.0, GetParam().requested, 2, 2});

    EXPECT_EQ(rig.device->format().block_size, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(
    Granularities, Small_AsioAudioDeviceBlockSize,
    ::testing::Values(BlockSizeCase{"on_a_step", {64, 512, 128, 64}, 192, 192},
                      BlockSizeCase{"between_steps", {64, 512, 128, 64}, 200, 128},
                      BlockSizeCase{"too_short", {64, 512, 128, 64}, 32, 128},
                      BlockSizeCase{"too_long", {64, 512, 128, 64}, 1024, 128},
                      BlockSizeCase{"a_power_of_two", {64, 1024, 512, -1}, 256, 256},
                      BlockSizeCase{"no_power_of_two", {64, 1024, 512, -1}, 192, 512},
                      BlockSizeCase{"the_only_size", {160, 160, 160, 0}, 160, 160},
                      BlockSizeCase{"not_the_only_size", {160, 160, 160, 0}, 256, 160}),
    [](const ::testing::TestParamInfo<BlockSizeCase>& info)
    {
        return std::string(info.param.name);
    });

TEST(Small_AsioAudioDevice, ARateTheDriverCanRunIsSet)
{
    const Rig rig;

    EXPECT_EQ(rig.device->format().sample_rate, 48000.0);
}

TEST(Small_AsioAudioDevice, ARateTheDriverCannotRunLeavesItsClockAlone)
{
    AsioDriverSetup setup;
    setup.rates = {44100.0};

    const Rig rig(setup);

    EXPECT_EQ(rig.device->format().sample_rate, 44100.0);
}

TEST(Small_AsioAudioDevice, ADriverWithoutAClockIsRefused)
{
    AsioDriverSetup setup;
    setup.rates = {};
    setup.clock = 0.0;

    EXPECT_THROW(Rig{setup}, std::runtime_error);
}

TEST(Small_AsioAudioDevice, ADriverWithTooFewInputsIsRefused)
{
    AsioDriverSetup setup;
    setup.channels = {1, 2};

    EXPECT_THROW(Rig{setup}, std::runtime_error);
}

TEST(Small_AsioAudioDevice, ADriverThatMixesSampleTypesIsRefused)
{
    AsioDriverSetup setup;
    setup.input_types = {AsioSampleType::Int32Lsb, AsioSampleType::Int16Lsb};

    EXPECT_THROW(Rig{setup}, std::runtime_error);
}

TEST(Small_AsioAudioDevice, ASampleTypeTheConverterLacksIsRefused)
{
    constexpr auto K_INT24 = static_cast<AsioSampleType>(17);
    AsioDriverSetup setup;
    setup.input_types = {K_INT24, K_INT24};

    EXPECT_THROW(Rig{setup}, std::runtime_error);
}

TEST(Small_AsioAudioDevice, ABlockCarriesTheInputThroughTheCallbackToTheOutputs)
{
    Rig rig;
    rig.device->start(pass_through);
    rig.driver->record(0, 1, block_of(0.25f));

    rig.driver->switch_to(1);

    EXPECT_EQ(rig.driver->half(2, 1), block_of(0.25f));
    EXPECT_EQ(rig.driver->half(3, 1), block_of(0.25f));
}

TEST(Small_AsioAudioDevice, ABlockLeavesTheHalfTheHardwarePlaysUntouched)
{
    Rig rig;
    rig.device->start(pass_through);

    rig.driver->switch_to(1);

    EXPECT_EQ(rig.driver->half(2, 0), block_of(InMemoryAsioDriver::K_STALE_SAMPLE));
}

TEST(Small_AsioAudioDevice, IntegerInputsReachTheCallbackAsFloats)
{
    AsioDriverSetup setup;
    setup.input_types = {AsioSampleType::Int32Lsb, AsioSampleType::Int32Lsb};
    Rig rig(setup);
    rig.device->start(pass_through);
    rig.driver->record(0, 0, std::vector<std::int32_t>(K_REQUESTED.block_size, K_INT32_HALF_SCALE));

    rig.driver->switch_to(0);

    EXPECT_EQ(rig.driver->half(2, 0), block_of(0.5f));
}

TEST(Small_AsioAudioDevice, ABlockWithoutACallbackIsSilentAndCounted)
{
    Rig rig;

    rig.driver->switch_to(0);

    EXPECT_EQ(rig.driver->half(2, 0), block_of(0.0f));
    EXPECT_EQ(rig.device->counters().no_callback.value(), 1u);
}

TEST(Small_AsioAudioDevice, ADriverThatFailsToTakeTheOutputsIsCounted)
{
    Rig rig;
    rig.device->start(pass_through);
    rig.driver->answer_ready_with(AsioStatus::NotPresent);

    rig.driver->switch_to(0);

    EXPECT_EQ(rig.device->counters().driver_error.value(), 1u);
}

TEST(Small_AsioAudioDevice, ADriverThatNeverWantsTheSignalIsNoError)
{
    AsioDriverSetup setup;
    setup.ready_answer = AsioStatus::NotPresent;
    Rig rig(setup);
    rig.device->start(pass_through);

    rig.driver->switch_to(0);

    EXPECT_EQ(rig.device->counters().driver_error.value(), 0u);
}

TEST(Small_AsioAudioDevice, ADriverThatDoesNotStartIsReported)
{
    AsioDriverSetup setup;
    setup.start_answer = AsioStatus::NotPresent;
    Rig rig(setup);

    EXPECT_THROW(rig.device->start(pass_through), std::runtime_error);
}

TEST(Small_AsioAudioDevice, DestroyingARunningDeviceStopsTheDriverBeforeItIsUnloaded)
{
    Rig rig;
    rig.device->start(pass_through);

    rig.device.reset();

    EXPECT_EQ(rig.journal, (std::vector<std::string>{"start", "stop", "unload"}));
}

TEST(Medium_AsioAudioDevice, ABlockPerformsNoHeapAllocation)
{
    Rig rig;
    rig.device->start(pass_through);
    rig.driver->switch_to(0);

    SushiDSP::test::AllocationTrap trap;
    trap.arm();
    rig.driver->switch_to(1);
    trap.disarm();

    EXPECT_EQ(trap.count(), 0);
}
