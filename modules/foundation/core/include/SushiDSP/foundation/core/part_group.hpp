/**************************************************************************/
/* part_group.hpp                                                         */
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
 * @file part_group.hpp
 * @brief Declares the parts that stand at one place of a circuit, on their bench.
 * @author Mustafa Garip
 */

#pragma once

#include <string>
#include <utility>

#include <SushiDSP/foundation/core/part_bench.hpp>

namespace SushiDSP
{
    /// @brief Passes the parts at one place of a circuit over a bench, each returned with the value
    /// to build with. Control thread only.
    class PartGroup
    {
        public:
            /// @brief Holds how far a voltage, a bias or a transformer's figure may move.
            static constexpr float K_NARROW = 1.5f;

            /// @param bench Where the parts are noted; it outlives the group.
            /// @param name What the place is called, e.g. "V1A".
            PartGroup(PartBench& bench, std::string name) : bench_(bench), name_(std::move(name))
            {
            }

            /// @brief Fits a resistor, in ohms.
            double resistor(const char* name, const char* label, double stock) const
            {
                return bench_.value(name_, name, label, PartKind::Resistor, stock);
            }

            /// @brief Fits a potentiometer by its whole track, in ohms.
            double pot(const char* name, const char* label, double stock) const
            {
                return bench_.value(name_, name, label, PartKind::Potentiometer, stock);
            }

            /// @brief Fits a capacitor, in farads.
            double capacitor(const char* name, const char* label, double stock) const
            {
                return bench_.value(name_, name, label, PartKind::Capacitor, stock);
            }

            /// @brief Fits an inductor, in henries.
            double inductor(const char* name, const char* label, double stock) const
            {
                return bench_.value(name_, name, label, PartKind::Inductor, stock);
            }

            /// @brief Fits a value that moves over K_NARROW only.
            template <typename Number>
            Number figure(const char* name, const char* label, PartKind kind, Number stock) const
            {
                return static_cast<Number>(bench_.value(name_, name, label, kind, stock, K_NARROW));
            }

            /// @brief Fits one of a list whose places are the values of an enumeration.
            template <typename Kind>
            Kind choice(const char* name, const char* label,
                        const std::vector<std::string>& choices, Kind stock) const
            {
                return static_cast<Kind>(
                    bench_.choice(name_, name, label, choices, static_cast<std::size_t>(stock)));
            }

            /// @brief Returns the ratio a part has to the drawing's.
            float ratio(const char* name) const
            {
                return bench_.ratio(name_, name);
            }

        private:
            /// @brief Notes the parts.
            PartBench& bench_;

            /// @brief Holds the place's name.
            std::string name_;
    };
} // namespace SushiDSP
