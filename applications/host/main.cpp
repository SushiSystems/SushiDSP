/**************************************************************************/
/* main.cpp                                                               */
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
 * @file main.cpp
 * @brief Runs a 440 Hz tone through the Tube Dreamer and the JMC 80 for three seconds.
 * @author Mustafa Garip
 */

#include <chrono>
#include <cstdio>
#include <iostream>
#include <memory>
#include <thread>

#include "sine_tone_node.hpp"
#include <SushiDSP/foundation/core/rig_graph.hpp>
#include <SushiDSP/foundation/core/core_counter_report.hpp>
#include <SushiDSP/foundation/core/counter_poll_thread.hpp>
#include <SushiDSP/foundation/device/device_counter_report.hpp>
#include <SushiDSP/foundation/device/sdl2_audio_device.hpp>
#include <SushiDSP/foundation/profile/profile.hpp>
#include <SushiDSP/foundation/profile/profile_session.hpp>
#include <SushiDSP/foundation/profile/sushidsp_profile_names.hpp>
#include <SushiDSP/nodes/jmc80/jmc80.hpp>
#include <SushiDSP/nodes/tubedreamer/tube_dreamer.hpp>

int main()
{
    SushiDSP::DeviceFormat requested{48000.0, 256, 0, 1};

    std::unique_ptr<SushiDSP::Sdl2AudioDevice> device;
    try
    {
        device = std::make_unique<SushiDSP::Sdl2AudioDevice>(requested);
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "Failed to open audio device: %s\n", error.what());
        return 1;
    }

    const SushiDSP::DeviceFormat actual = device->format();
    std::printf("Opened audio device: %.0f Hz, %u frames/block, %u output channel(s)\n",
                actual.sample_rate, actual.block_size, actual.output_channels);

    SushiDSP::RigGraph rig(actual.block_size, 4);

    // The node controls are set once here; applications/host/README.md says why.
    auto tube_dreamer = std::make_unique<SushiDSP::TubeDreamer>();
    tube_dreamer->set_drive(0.7f);
    tube_dreamer->set_tone(0.5f);
    tube_dreamer->set_level(0.0f); // Level is in dB; 0 dB is the pedal's unity-ish output

    // The rig ends at the amplifier with no cabinet node; see applications/host/README.md.
    auto jmc80 = std::make_unique<SushiDSP::Jmc80>();
    jmc80->set_parameter_for_control_thread("preamp", 0.7f);
    jmc80->set_parameter_for_control_thread("master", 0.0f);
    jmc80->set_parameter_for_control_thread("bass", 0.5f);
    jmc80->set_parameter_for_control_thread("middle", 0.4f);
    jmc80->set_parameter_for_control_thread("treble", 0.7f);
    jmc80->set_parameter_for_control_thread("presence", 0.6f);

    const SushiDSP::NodeHandle source_handle =
        rig.add_node(std::make_unique<SushiDSP::SineToneNode>(440.0f));
    const SushiDSP::NodeHandle tube_dreamer_handle = rig.add_node(std::move(tube_dreamer));
    const SushiDSP::NodeHandle jmc80_handle = rig.add_node(std::move(jmc80));
    rig.connect(source_handle, tube_dreamer_handle);
    rig.connect(tube_dreamer_handle, jmc80_handle);

    SushiDSP::PrepareInfo info{actual.sample_rate, actual.block_size, actual.output_channels};
    rig.compile(info);

    // SD_PROFILE_CONFIG names a profiler configuration; without it nothing is recorded.
    SushiDSP::profile::ProfileSession profiling(std::cout);
    const SushiDSP::profile::ProfileStart profile_start = profiling.start_from_environment();
    if (!profile_start.started() &&
        profile_start.status != SushiDSP::profile::ProfileStartStatus::NotRequested)
    {
        std::fprintf(stderr, "Profiling did not start: %s\n", profile_start.message.c_str());
    }

    SushiDSP::DeviceCounterReport device_report;
    device_report.add_device(*device);
    SushiDSP::CoreCounterReport core_report;
    SushiDSP::CounterPollThread counter_poller(
        [&]
        {
            device_report.poll();
            core_report.poll();
        });

    device->start(
        [&rig](const float* const* inputs, float* const* outputs, std::uint32_t frames)
        {
            SD_ZONE_GROUP(SushiDSP::profile::names::K_PROCESS_ZONE,
                          SushiDSP::profile::names::K_SESSION_GROUP);
            SushiDSP::ProcessContext context{outputs, inputs, frames, 0.0};
            rig.process(context);
        });

    std::printf(
        "Playing a 440 Hz test tone through the Tube Dreamer into the JMC 80 for 3 seconds...\n");
    std::this_thread::sleep_for(std::chrono::seconds(3));

    device->stop();
    static_cast<void>(profiling.finish());
    std::printf("Stopped.\n");

    return 0;
}
