/**************************************************************************/
/* gear_bench.cpp                                                         */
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
 * @file gear_bench.cpp
 * @brief Implements what any gear with parts and sockets is built on.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/circuits/amplifier/gear_bench.hpp>

#include <algorithm>

namespace SushiDSP
{
    GearBench::GearBench(const GearModification& modification, double sample_rate,
                         std::uint32_t max_samples, const PanelControls& controls)
        : modification_(modification), sample_rate_(sample_rate), max_samples_(max_samples),
          controls_(controls), parts_(modification.parts),
          stopped_(std::make_shared<std::atomic<bool>>(false))
    {
    }

    double GearBench::sample_rate() const noexcept
    {
        return sample_rate_;
    }

    PartBench& GearBench::parts() noexcept
    {
        return parts_;
    }

    std::unique_ptr<PanelStage> GearBench::program(const GearSocket& socket,
                                                   const ProgramLevels& levels)
    {
        const bool known = std::any_of(sockets_.begin(), sockets_.end(),
                                       [&socket](const GearSocket& other)
                                       {
                                           return other.id == socket.id;
                                       });
        if (!known)
        {
            sockets_.push_back(socket);
        }
        const auto found = modification_.programs.find(socket.id);
        if (found == modification_.programs.end() || found->second == nullptr)
        {
            return nullptr;
        }
        return std::make_unique<ProgramStage>(*found->second, sample_rate_, max_samples_, controls_,
                                              levels, stopped_);
    }

    const std::vector<GearSocket>& GearBench::sockets() const noexcept
    {
        return sockets_;
    }

    std::shared_ptr<const std::atomic<bool>> GearBench::stopped() const noexcept
    {
        return stopped_;
    }
} // namespace SushiDSP
