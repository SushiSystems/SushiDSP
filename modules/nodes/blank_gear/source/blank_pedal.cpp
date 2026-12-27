/**************************************************************************/
/* blank_pedal.cpp                                                        */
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
 * @file blank_pedal.cpp
 * @brief Implements the pedal a person writes from nothing.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/blank_gear/blank_pedal.hpp>

namespace SushiDSP
{
    namespace
    {
        constexpr const char* K_TYPE_ID = "sushidsp.blank_pedal";

        std::unique_ptr<AudioNode> make_blank_pedal(const PrepareInfo&)
        {
            return std::make_unique<BlankPedal>();
        }
    } // namespace

    BlankPedal::BlankPedal() : BlankGear(K_TYPE_ID, {{"pedal", "Pedal", false}})
    {
    }

    bool BlankPedal::runs(std::size_t) const
    {
        return true;
    }

    const NodeDescriptor& blank_pedal_descriptor()
    {
        static const NodeDescriptor descriptor{
            K_TYPE_ID,
            "Blank Pedal",
            BlankGear::parameters().descriptors(),
            BlankGear::parameters().count(),
            PortLayout{1, 1},
            &make_blank_pedal,
        };
        return descriptor;
    }
} // namespace SushiDSP
