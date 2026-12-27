/**************************************************************************/
/* part_bench.hpp                                                         */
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
 * @file part_bench.hpp
 * @brief Declares the bench a circuit's parts pass over while it is built.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include <SushiDSP/foundation/core/gear_modification.hpp>

namespace SushiDSP
{
    /// @brief Hands a circuit its parts while it is built: notes each one with the value in the
    /// drawing and returns the value to build with. The drawing's numbers stay where the circuit
    /// has them, and an unchanged part is returned as it came. Control thread only.
    class PartBench
    {
        public:
            /// @brief Holds how far a value may move from the drawing's, over it and under it.
            static constexpr float K_WIDEST = 4.0f;

            /// @brief Lays out a bench without a change.
            PartBench() = default;

            /// @param changes The parts that differ from the drawing.
            explicit PartBench(PartValues changes);

            /// @brief Notes a part and returns the value to build with.
            /// @param group Where it stands; the same part seen twice is noted once.
            /// @param name The part's name inside its group, in snake_case.
            /// @param stock The drawing's value; 0 is a part that is not there and is not noted.
            /// @param widest How far the value may move from the stock one, over it and under it.
            double value(const std::string& group, const char* name, const char* label,
                         PartKind kind, double stock, float widest = K_WIDEST);

            /// @brief Notes a part that is one of a list and returns the place to build with.
            /// @param stock The drawing's choice.
            std::size_t choice(const std::string& group, const char* name, const char* label,
                               const std::vector<std::string>& choices, std::size_t stock);

            /// @brief Returns the ratio a part has to the drawing's, 1 for an unchanged one.
            float ratio(const std::string& group, const char* name, float widest = K_WIDEST) const;

            /// @brief Lists the parts noted so far, in the order they came.
            const std::vector<Part>& parts() const noexcept;

        private:
            /// @brief Returns the id of a part.
            static std::string id_of(const std::string& group, const char* name);

            /// @brief Notes a part unless it was noted before.
            void note(Part part);

            PartValues changes_;
            std::vector<Part> parts_;
    };
} // namespace SushiDSP
