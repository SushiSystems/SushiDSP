/**************************************************************************/
/* blank_amplifier.cpp                                                    */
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
 * @file blank_amplifier.cpp
 * @brief Implements the amplifier a person writes from nothing.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/blank_gear/blank_amplifier.hpp>

namespace SushiDSP
{
    namespace
    {
        constexpr const char* K_TYPE_ID = "sushidsp.blank_amplifier";

        std::unique_ptr<AudioNode> make_blank_amplifier(const PrepareInfo&)
        {
            return std::make_unique<BlankAmplifier>();
        }
    } // namespace

    BlankAmplifier::BlankAmplifier()
        : BlankGear(K_TYPE_ID, {{"preamp", "Preamp", false}, {"power_amp", "Power amp", false}})
    {
    }

    void BlankAmplifier::set_section(AmplifierSection section)
    {
        section_ = section;
    }

    AmplifierSection BlankAmplifier::section() const
    {
        return section_;
    }

    bool BlankAmplifier::runs(std::size_t socket) const
    {
        const AmplifierSection silent =
            socket == 0 ? AmplifierSection::PowerAmp : AmplifierSection::Preamp;
        return section_ != silent;
    }

    const NodeDescriptor& blank_amplifier_descriptor()
    {
        static const NodeDescriptor descriptor{
            K_TYPE_ID,
            "Blank Amp",
            BlankGear::parameters().descriptors(),
            BlankGear::parameters().count(),
            PortLayout{1, 1},
            &make_blank_amplifier,
        };
        return descriptor;
    }
} // namespace SushiDSP
