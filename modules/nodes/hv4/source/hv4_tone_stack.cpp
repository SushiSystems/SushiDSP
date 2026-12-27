/**************************************************************************/
/* hv4_tone_stack.cpp                                                     */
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
 * @file hv4_tone_stack.cpp
 * @brief Builds channel 3's FMV deck from the dossier's five component values.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/hv4/hv4_tone_stack.hpp>

namespace SushiDSP
{
    namespace
    {
        // Dossier section 4 "Values" gives the seven components; R40 is not one of them.
        constexpr FmvComponents K_HV4_CHANNEL3_STACK{560e-12f, 22e-9f, 22e-9f, 39e3f,
                                                     1e6f,     22e3f,  220e3f};
    } // namespace

    Hv4ToneStack::Hv4ToneStack(double sample_rate, const FmvComponents& components)
        : stack_(sample_rate, components)
    {
    }

    const FmvComponents& Hv4ToneStack::drawing()
    {
        return K_HV4_CHANNEL3_STACK;
    }

    void Hv4ToneStack::set_bass(float normalized)
    {
        stack_.set_bass(normalized);
    }
    void Hv4ToneStack::set_middle(float normalized)
    {
        stack_.set_middle(normalized);
    }
    void Hv4ToneStack::set_treble(float normalized)
    {
        stack_.set_treble(normalized);
    }

    float Hv4ToneStack::process_sample(float input)
    {
        return stack_.process_sample(input * K_INPUT_RESISTOR_ATTENUATION);
    }

    void Hv4ToneStack::reset()
    {
        stack_.reset();
    }
} // namespace SushiDSP
