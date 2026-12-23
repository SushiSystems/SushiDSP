/**************************************************************************/
/* steinberg_asio_backend.cpp                                             */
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
 * @file steinberg_asio_backend.cpp
 * @brief Implements the ASIO backend over the Steinberg ASIO SDK.
 * @author Mustafa Garip
 */

#include "steinberg_asio_backend.hpp"

#include <array>
#include <stdexcept>
#include <utility>

#include <windows.h>

#include "asiosys.h"
#include "asio.h"
#include "asiodrivers.h"

#include <SushiDSP/foundation/core/rt_counter_report.hpp>
#include <SushiDSP/foundation/device/asio_callback_router.hpp>
#include <SushiDSP/foundation/device/asio_driver_types.hpp>

#include "asio_buffer_infos.hpp"

// asiodrivers.cpp defines both and no SDK header declares them (modules/foundation/device/README.md).
extern AsioDrivers* asioDrivers;
extern bool loadAsioDriver(char* name);

namespace SushiDSP
{
    namespace
    {
        static_assert(static_cast<long>(AsioStatus::Ok) == ASE_OK);
        static_assert(static_cast<long>(AsioStatus::NotPresent) == ASE_NotPresent);
        static_assert(static_cast<long>(AsioSampleType::Int16Lsb) == ASIOSTInt16LSB);
        static_assert(static_cast<long>(AsioSampleType::Int32Lsb) == ASIOSTInt32LSB);
        static_assert(static_cast<long>(AsioSampleType::Float32Lsb) == ASIOSTFloat32LSB);
        static_assert(static_cast<long>(AsioMessageSelector::SelectorSupported) == kAsioSelectorSupported);
        static_assert(static_cast<long>(AsioMessageSelector::EngineVersion) == kAsioEngineVersion);
        static_assert(static_cast<long>(AsioMessageSelector::ResetRequest) == kAsioResetRequest);
        static_assert(static_cast<long>(AsioMessageSelector::ResyncRequest) == kAsioResyncRequest);
        static_assert(static_cast<long>(AsioMessageSelector::LatenciesChanged) == kAsioLatenciesChanged);
        static_assert(static_cast<long>(AsioMessageSelector::SupportsTimeInfo) == kAsioSupportsTimeInfo);
        static_assert(static_cast<long>(AsioMessageSelector::Overload) == kAsioOverload);

        /// @brief Holds the bytes getDriverNames() writes per name.
        constexpr std::size_t K_DRIVER_NAME_BYTES = 32;

        /// @brief Holds more drivers than any machine plausibly registers.
        constexpr std::size_t K_MAX_DRIVERS = 64;

        /// @brief Returns @p error as the status it stands for.
        AsioStatus to_status(ASIOError error) noexcept
        {
            return static_cast<AsioStatus>(error);
        }

        /// @brief Forwards the block of a driver that sends time stamps although they were declined.
        ASIOTime* buffer_switch_time_info(ASIOTime* /*time*/, long half, ASIOBool direct_process)
        {
            AsioCallbackRouter::buffer_switch(half, direct_process);
            return nullptr;
        }

        /// @brief Keeps the SDK's one process-wide driver loaded.
        class LoadedDriver final
        {
            public:
                /// @brief Loads the driver called @p name.
                /// @throws std::runtime_error when the SDK does not know it or cannot load it.
                explicit LoadedDriver(std::string name)
                {
                    if (!loadAsioDriver(name.data()))
                    {
                        throw std::runtime_error("ASIO driver '" + name + "' could not be loaded");
                    }
                }

                ~LoadedDriver()
                {
                    ASIOExit();
                    // ASIOExit leaves a driver loaded when its ASIOInit failed.
                    asioDrivers->removeCurrentDriver();
                }

                LoadedDriver(const LoadedDriver&) = delete;
                LoadedDriver& operator=(const LoadedDriver&) = delete;
                LoadedDriver(LoadedDriver&&) = delete;
                LoadedDriver& operator=(LoadedDriver&&) = delete;
        };

        /// @brief An ASIO driver driven through the SDK's C functions.
        class SteinbergAsioDriver final : public AsioDriver
        {
            public:
                /// @brief Loads and initialises the driver called @p name.
                /// @throws std::runtime_error with the driver's own words when it refuses.
                explicit SteinbergAsioDriver(const std::string& name)
                    : name_(name), driver_(std::make_unique<LoadedDriver>(name))
                {
                    ASIODriverInfo info{};
                    info.asioVersion = 2;
                    // The desktop window stands in for the application window a console host lacks.
                    info.sysRef = GetDesktopWindow();
                    if (ASIOInit(&info) != ASE_OK)
                    {
                        throw std::runtime_error("ASIO driver '" + name_ +
                                                 "' did not start up: " + info.errorMessage);
                    }
                }

                ~SteinbergAsioDriver() override
                {
                    if (has_buffers_)
                    {
                        ASIODisposeBuffers();
                    }
                    driver_.reset();
                    if (listener_ != nullptr)
                    {
                        AsioCallbackRouter::detach(*listener_);
                    }
                }

                SteinbergAsioDriver(const SteinbergAsioDriver&) = delete;
                SteinbergAsioDriver& operator=(const SteinbergAsioDriver&) = delete;
                SteinbergAsioDriver(SteinbergAsioDriver&&) = delete;
                SteinbergAsioDriver& operator=(SteinbergAsioDriver&&) = delete;

                const std::string& name() const noexcept override
                {
                    return name_;
                }

                AsioStatus read_channel_counts(AsioChannelCounts& counts) override
                {
                    long inputs = 0;
                    long outputs = 0;
                    const AsioStatus status = to_status(ASIOGetChannels(&inputs, &outputs));
                    counts.inputs = static_cast<std::uint32_t>(inputs);
                    counts.outputs = static_cast<std::uint32_t>(outputs);
                    return status;
                }

                AsioStatus read_block_sizes(AsioBlockSizes& sizes) override
                {
                    long minimum = 0;
                    long maximum = 0;
                    long preferred = 0;
                    long granularity = 0;
                    const AsioStatus status =
                        to_status(ASIOGetBufferSize(&minimum, &maximum, &preferred, &granularity));
                    sizes = AsioBlockSizes{minimum, maximum, preferred, granularity};
                    return status;
                }

                bool can_run_at(double sample_rate) override
                {
                    return ASIOCanSampleRate(sample_rate) == ASE_OK;
                }

                AsioStatus set_sample_rate(double sample_rate) override
                {
                    return to_status(ASIOSetSampleRate(sample_rate));
                }

                AsioStatus read_sample_rate(double& sample_rate) override
                {
                    return to_status(ASIOGetSampleRate(&sample_rate));
                }

                AsioStatus read_sample_type(AsioDirection direction, std::uint32_t channel,
                                            AsioSampleType& type) override
                {
                    ASIOChannelInfo info{};
                    info.channel = static_cast<long>(channel);
                    info.isInput = direction == AsioDirection::Input ? ASIOTrue : ASIOFalse;
                    const AsioStatus status = to_status(ASIOGetChannelInfo(&info));
                    type = static_cast<AsioSampleType>(info.type);
                    return status;
                }

                AsioStatus create_buffers(const DeviceFormat& format, AsioDriverListener& listener,
                                          std::vector<AsioDoubleBuffer>& buffers) override
                {
                    infos_ = make_asio_buffer_infos<ASIOBufferInfo>(format);
                    // Attached before the call, inside which a driver may already send messages.
                    listener_ = &listener;
                    AsioCallbackRouter::attach(listener);
                    const AsioStatus status = to_status(
                        ASIOCreateBuffers(infos_.data(), static_cast<long>(infos_.size()),
                                          static_cast<long>(format.block_size), &callbacks_));
                    has_buffers_ = status == AsioStatus::Ok;
                    buffers = read_asio_double_buffers(infos_);
                    return status;
                }

                AsioStatus start() override
                {
                    return to_status(ASIOStart());
                }

                AsioStatus stop() override
                {
                    return to_status(ASIOStop());
                }

                AsioStatus signal_output_ready() noexcept override
                {
                    return to_status(ASIOOutputReady());
                }

                void add_counters_to(RtCounterReporter& reporter) const override
                {
                    reporter.add("orphan_switch", AsioCallbackRouter::orphan_switches());
                }

            private:
                /// @brief The name it was opened by.
                std::string name_;

                /// @brief Keeps the driver loaded.
                std::unique_ptr<LoadedDriver> driver_;

                /// @brief What the driver calls; it keeps the address, so this lives as long as it does.
                ASIOCallbacks callbacks_{&AsioCallbackRouter::buffer_switch,
                                         &AsioCallbackRouter::sample_rate_did_change,
                                         &AsioCallbackRouter::answer_message,
                                         &buffer_switch_time_info};

                /// @brief The buffers asked for, inputs first.
                std::vector<ASIOBufferInfo> infos_;

                /// @brief Who receives the callbacks, or null before create_buffers().
                AsioDriverListener* listener_ = nullptr;

                /// @brief Whether the driver holds buffers to dispose of.
                bool has_buffers_ = false;
        };
    } // namespace

    std::string SteinbergAsioBackend::label() const
    {
        return "Steinberg SDK";
    }

    std::vector<std::string> SteinbergAsioBackend::driver_names() const
    {
        std::array<std::array<char, K_DRIVER_NAME_BYTES>, K_MAX_DRIVERS> storage{};
        std::array<char*, K_MAX_DRIVERS> pointers{};
        for (std::size_t index = 0; index < K_MAX_DRIVERS; ++index)
        {
            pointers[index] = storage[index].data();
        }

        AsioDrivers drivers;
        const long count = drivers.getDriverNames(pointers.data(), static_cast<long>(K_MAX_DRIVERS));
        std::vector<std::string> names;
        for (long index = 0; index < count; ++index)
        {
            names.emplace_back(pointers[static_cast<std::size_t>(index)]);
        }
        return names;
    }

    std::unique_ptr<AsioDriver> SteinbergAsioBackend::open(const std::string& driver_name) const
    {
        return std::make_unique<SteinbergAsioDriver>(driver_name);
    }
} // namespace SushiDSP
