/**************************************************************************/
/* part_bench.cpp                                                         */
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
 * @file part_bench.cpp
 * @brief Implements the bench a circuit's parts pass over while it is built.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/core/part_bench.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <utility>

namespace SushiDSP
{
    PartBench::PartBench(PartValues changes) : changes_(std::move(changes))
    {
    }

    std::string PartBench::id_of(const std::string& group, const char* name)
    {
        std::string id;
        for (const char letter : group)
        {
            const int code = static_cast<unsigned char>(letter);
            id.push_back(std::isalnum(code) != 0 ? static_cast<char>(std::tolower(code)) : '_');
        }
        return id + "." + name;
    }

    void PartBench::note(Part part)
    {
        const bool known = std::any_of(parts_.begin(), parts_.end(),
                                       [&part](const Part& other)
                                       {
                                           return other.id == part.id;
                                       });
        if (!known)
        {
            parts_.push_back(std::move(part));
        }
    }

    float PartBench::ratio(const std::string& group, const char* name, float widest) const
    {
        const auto change = changes_.find(id_of(group, name));
        if (change == changes_.end() || !std::isfinite(change->second))
        {
            return 1.0f;
        }
        return std::clamp(change->second, 1.0f / widest, widest);
    }

    double PartBench::value(const std::string& group, const char* name, const char* label,
                            PartKind kind, double stock, float widest)
    {
        if (stock == 0.0)
        {
            return stock;
        }
        note({id_of(group, name), group, label, kind, stock, 1.0f / widest, widest, {}});
        return stock * static_cast<double>(ratio(group, name, widest));
    }

    std::size_t PartBench::choice(const std::string& group, const char* name, const char* label,
                                  const std::vector<std::string>& choices, std::size_t stock)
    {
        note({id_of(group, name), group, label, PartKind::Choice, static_cast<double>(stock), 0.0f,
              static_cast<float>(choices.size() - 1), choices});
        const auto change = changes_.find(id_of(group, name));
        if (change == changes_.end() || !(change->second >= 0.0f) ||
            change->second >= static_cast<float>(choices.size()))
        {
            return stock;
        }
        return static_cast<std::size_t>(change->second);
    }

    const std::vector<Part>& PartBench::parts() const noexcept
    {
        return parts_;
    }
} // namespace SushiDSP
