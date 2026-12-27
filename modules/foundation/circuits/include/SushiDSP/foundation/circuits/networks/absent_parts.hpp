/**************************************************************************/
/* absent_parts.hpp                                                       */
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
 * @file absent_parts.hpp
 * @brief Defines the values a netlist stamps for a part its circuit does not have.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

namespace SushiDSP
{
    /// @brief Returns a series resistor's value, one ohm where the circuit has a wire.
    constexpr double present_series_ohms(double ohms)
    {
        return ohms > 0.0 ? ohms : 1.0;
    }

    /// @brief Returns a shunt resistor's value, ten gigaohms where the circuit has none.
    constexpr double present_shunt_ohms(double ohms)
    {
        return ohms > 0.0 ? ohms : 1.0e10;
    }

    /// @brief Returns a capacitor's value, a thousandth of a picofarad where the circuit has none.
    constexpr double present_farads(double farads)
    {
        return farads > 0.0 ? farads : 1.0e-15;
    }
} // namespace SushiDSP
