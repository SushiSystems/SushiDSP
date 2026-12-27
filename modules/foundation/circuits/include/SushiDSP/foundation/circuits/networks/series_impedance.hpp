/**************************************************************************/
/* series_impedance.hpp                                                   */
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
 * @file series_impedance.hpp
 * @brief Places a first-order impedance in a network's netlist.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>

#include <SushiDSP/foundation/circuits/networks/absent_parts.hpp>
#include <SushiDSP/foundation/circuits/networks/first_order_impedance.hpp>

namespace SushiDSP
{
    /// @brief Places an impedance between two nodes: a resistor, then another beside a capacitor.
    ///
    /// It adds two resistors and one capacitor, which a plain resistance leaves out of circuit.
    /// @param through The node between the two resistors, which nothing else touches.
    /// @pre impedance falls or stays level as the frequency rises.
    template <typename Netlist>
    void place_series_impedance(Netlist& netlist, std::size_t from, std::size_t through,
                                std::size_t to, const FirstOrderImpedance& impedance)
    {
        const bool falls = impedance.pole_seconds > impedance.zero_seconds;
        const double high = falls ? impedance.ohms_above_corner() : impedance.ohms;
        const double bypassed = impedance.ohms - high;
        netlist.resistor(from, through, present_series_ohms(high));
        netlist.resistor(through, to, present_series_ohms(bypassed));
        netlist.capacitor(through, to,
                          present_farads(falls ? impedance.pole_seconds / bypassed : 0.0));
    }
} // namespace SushiDSP
