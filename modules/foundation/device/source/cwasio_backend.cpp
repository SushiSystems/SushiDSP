/**************************************************************************/
/* cwasio_backend.cpp                                                     */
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
 * @file cwasio_backend.cpp
 * @brief Implements the ASIO backend over cwASIO.
 * @author Mustafa Garip
 */

#include "cwasio_backend.hpp"

#include <array>
#include <stdexcept>
#include <utility>

#include <windows.h>

extern "C"
{
#include <cwASIO.h>
}

#include <SushiDSP/foundation/core/rt_counter_report.hpp>
#include <SushiDSP/foundation/device/asio_callback_router.hpp>
#include <SushiDSP/foundation/device/asio_driver_types.hpp>

#include "asio_buffer_infos.hpp"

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

        /// @brief Holds one driver of the machine's list.
        struct Registration
        {
                std::string name; /**< The name a user sees. */
                std::string id;   /**< The class identifier cwASIO loads it by. */
        };

        /// @brief Unloads a driver cwASIOload() loaded.
        struct DriverUnloader
        {
                void operator()(cwASIODriver* driver) const noexcept
                {
                    cwASIOunload(driver);
                }
        };

        using LoadedDriver = std::unique_ptr<cwASIODriver, DriverUnloader>;

        /// @brief Adds one driver to the std::vector<Registration> behind @p context.
        bool add_registration(void* context, const char* name, const char* id,
                              const char* description) noexcept
        {
            const bool is_loadable = name != nullptr && id != nullptr && id[0] != '\0';
            if (is_loadable)
            {
                // The description is the name the Steinberg SDK shows, so a saved choice fits both.
                const bool is_described = description != nullptr && description[0] != '\0';
                static_cast<std::vector<Registration>*>(context)->push_back(
                    Registration{is_described ? description : name, id});
            }
            return true;
        }

        /// @brief Reads the machine's list of drivers; a machine without the list has none.
        std::vector<Registration> read_registrations()
        {
            std::vector<Registration> registrations;
            static_cast<void>(cwASIOenumerate(&add_registration, &registrations));
            return registrations;
        }

        /// @brief Returns @p error as the status it stands for.
        AsioStatus to_status(cwASIOError error) noexcept
        {
            return static_cast<AsioStatus>(error);
        }

        /// @brief Forwards the block of a driver that sends time stamps although they were declined.
        cwASIOTime* buffer_switch_time_info(cwASIOTime* /*time*/, long half, cwASIOBool direct_process)
        {
            AsioCallbackRouter::buffer_switch(half, direct_process);
            return nullptr;
        }

        /// @brief An ASIO driver driven through cwASIO's native interface.
        class CwAsioDriver final : public AsioDriver
        {
            public:
                /// @brief Takes a loaded driver and initialises it.
                /// @throws std::runtime_error with the driver's own words when it refuses.
                CwAsioDriver(LoadedDriver driver, std::string name)
                    : driver_(std::move(driver)), name_(std::move(name))
                {
                    // The desktop window stands in for the application window a console host lacks.
                    if (calls().init(driver_.get(), GetDesktopWindow()) == ASIOFalse)
                    {
                        std::array<char, 125> reason{};
                        calls().getErrorMessage(driver_.get(), reason.data());
                        throw std::runtime_error("ASIO driver '" + name_ +
                                                 "' did not start up: " + reason.data());
                    }
                }

                ~CwAsioDriver() override
                {
                    if (has_buffers_)
                    {
                        calls().disposeBuffers(driver_.get());
                    }
                    driver_.reset();
                    if (listener_ != nullptr)
                    {
                        AsioCallbackRouter::detach(*listener_);
                    }
                }

                CwAsioDriver(const CwAsioDriver&) = delete;
                CwAsioDriver& operator=(const CwAsioDriver&) = delete;
                CwAsioDriver(CwAsioDriver&&) = delete;
                CwAsioDriver& operator=(CwAsioDriver&&) = delete;

                const std::string& name() const noexcept override
                {
                    return name_;
                }

                AsioStatus read_channel_counts(AsioChannelCounts& counts) override
                {
                    long inputs = 0;
                    long outputs = 0;
                    const AsioStatus status =
                        to_status(calls().getChannels(driver_.get(), &inputs, &outputs));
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
                    const AsioStatus status = to_status(calls().getBufferSize(
                        driver_.get(), &minimum, &maximum, &preferred, &granularity));
                    sizes = AsioBlockSizes{minimum, maximum, preferred, granularity};
                    return status;
                }

                bool can_run_at(double sample_rate) override
                {
                    return calls().canSampleRate(driver_.get(), sample_rate) == ASE_OK;
                }

                AsioStatus set_sample_rate(double sample_rate) override
                {
                    return to_status(calls().setSampleRate(driver_.get(), sample_rate));
                }

                AsioStatus read_sample_rate(double& sample_rate) override
                {
                    return to_status(calls().getSampleRate(driver_.get(), &sample_rate));
                }

                AsioStatus read_sample_type(AsioDirection direction, std::uint32_t channel,
                                            AsioSampleType& type) override
                {
                    cwASIOChannelInfo info{};
                    info.channel = static_cast<long>(channel);
                    info.isInput = direction == AsioDirection::Input ? ASIOTrue : ASIOFalse;
                    const AsioStatus status = to_status(calls().getChannelInfo(driver_.get(), &info));
                    type = static_cast<AsioSampleType>(info.type);
                    return status;
                }

                AsioStatus create_buffers(const DeviceFormat& format, AsioDriverListener& listener,
                                          std::vector<AsioDoubleBuffer>& buffers) override
                {
                    infos_ = make_asio_buffer_infos<cwASIOBufferInfo>(format);
                    // Attached before the call, inside which a driver may already send messages.
                    listener_ = &listener;
                    AsioCallbackRouter::attach(listener);
                    const AsioStatus status = to_status(calls().createBuffers(
                        driver_.get(), infos_.data(), static_cast<long>(infos_.size()),
                        static_cast<long>(format.block_size), &callbacks_));
                    has_buffers_ = status == AsioStatus::Ok;
                    buffers = read_asio_double_buffers(infos_);
                    return status;
                }

                AsioStatus start() override
                {
                    return to_status(calls().start(driver_.get()));
                }

                AsioStatus stop() override
                {
                    return to_status(calls().stop(driver_.get()));
                }

                AsioStatus signal_output_ready() noexcept override
                {
                    return to_status(calls().outputReady(driver_.get()));
                }

                void add_counters_to(RtCounterReporter& reporter) const override
                {
                    reporter.add("orphan_switch", AsioCallbackRouter::orphan_switches());
                }

            private:
                /// @brief Returns the driver's table of functions.
                [[nodiscard]] const cwASIODriverVtbl& calls() const noexcept
                {
                    return *driver_->lpVtbl;
                }

                /// @brief The driver, unloaded on destruction.
                LoadedDriver driver_;

                /// @brief The name it was opened by.
                std::string name_;

                /// @brief What the driver calls; it keeps the address, so this lives as long as it does.
                cwASIOCallbacks callbacks_{&AsioCallbackRouter::buffer_switch,
                                           &AsioCallbackRouter::sample_rate_did_change,
                                           &AsioCallbackRouter::answer_message,
                                           &buffer_switch_time_info};

                /// @brief The buffers asked for, inputs first.
                std::vector<cwASIOBufferInfo> infos_;

                /// @brief Who receives the callbacks, or null before create_buffers().
                AsioDriverListener* listener_ = nullptr;

                /// @brief Whether the driver holds buffers to dispose of.
                bool has_buffers_ = false;
        };
    } // namespace

    std::string CwAsioBackend::label() const
    {
        return "cwASIO";
    }

    std::vector<std::string> CwAsioBackend::driver_names() const
    {
        std::vector<std::string> names;
        for (Registration& registration : read_registrations())
        {
            names.push_back(std::move(registration.name));
        }
        return names;
    }

    std::unique_ptr<AsioDriver> CwAsioBackend::open(const std::string& driver_name) const
    {
        for (const Registration& registration : read_registrations())
        {
            if (registration.name != driver_name)
            {
                continue;
            }
            cwASIODriver* driver = nullptr;
            const long error = cwASIOload(registration.id.c_str(), &driver);
            if (error != ASE_OK || driver == nullptr)
            {
                throw std::runtime_error("ASIO driver '" + driver_name +
                                         "' could not be loaded (error " + std::to_string(error) + ")");
            }
            return std::make_unique<CwAsioDriver>(LoadedDriver(driver), driver_name);
        }
        throw std::runtime_error("ASIO driver '" + driver_name + "' is not registered");
    }
} // namespace SushiDSP
