/**************************************************************************/
/* number_text.cpp                                                        */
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
 * @file number_text.cpp
 * @brief Implements how a value is written on screen and read back from what a person types.
 * @author Mustafa Garip
 */

#include "ui/number_text.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace ui
{
    namespace
    {
        /// @brief Returns a text without the spaces round it.
        std::string trimmed(const std::string& text)
        {
            constexpr const char* K_SPACES = " \t";
            const std::size_t first = text.find_first_not_of(K_SPACES);
            return first == std::string::npos
                       ? std::string()
                       : text.substr(first, text.find_last_not_of(K_SPACES) - first + 1);
        }

        /// @brief Returns a text in small letters.
        std::string lowered(std::string text)
        {
            std::transform(text.begin(), text.end(), text.begin(),
                           [](unsigned char letter)
                           {
                               return static_cast<char>(std::tolower(letter));
                           });
            return text;
        }

        /// @brief Reports whether a text ends with another, whatever the size of the letters.
        bool ends_with(const std::string& text, const std::string& end)
        {
            return text.size() >= end.size() &&
                   lowered(text.substr(text.size() - end.size())) == lowered(end);
        }

        /// @brief Returns the power of a thousand a letter stands for, or 0 for no such letter.
        double size_of(char letter) noexcept
        {
            switch (letter)
            {
            case 'M':
                return 1.0e6;
            case 'k':
            case 'K':
                return 1.0e3;
            case 'R':
                return 1.0;
            case 'm':
                return 1.0e-3;
            case 'u':
                return 1.0e-6;
            case 'n':
                return 1.0e-9;
            case 'p':
                return 1.0e-12;
            default:
                return 0.0;
            }
        }

        /// @brief Reads the digits a drawing writes after the letter, as the 7 of "4k7".
        /// @return The fraction they stand for, or nullopt when there is anything but digits.
        std::optional<double> fraction_in(const std::string& digits)
        {
            const bool are_digits = std::all_of(digits.begin(), digits.end(),
                                                [](unsigned char letter)
                                                {
                                                    return std::isdigit(letter) != 0;
                                                });
            return are_digits ? std::optional<double>(std::strtod(("0." + digits).c_str(), nullptr))
                              : std::nullopt;
        }

        /// @brief Replaces every occurrence of a word.
        void replace_all(std::string& text, const std::string& word, const std::string& other)
        {
            for (std::size_t at = text.find(word); at != std::string::npos;
                 at = text.find(word, at + other.size()))
            {
                text.replace(at, word.size(), other);
            }
        }

        /// @brief Reports whether a parameter is a plain sweep, which reads from 0 to 10.
        bool is_plain(const SushiDSP::ParameterDescriptor& param) noexcept
        {
            return param.unit[0] == '\0' && param.min == 0.0f && param.max == 1.0f;
        }
    } // namespace

    std::optional<double> number_in(const std::string& text, const std::string& unit)
    {
        std::string typed = trimmed(text);
        replace_all(typed, ",", ".");
        replace_all(typed, "\xC2\xB5", "u");
        const bool is_number = !typed.empty() &&
                               typed.find_first_not_of("+-.0123456789") != 0 &&
                               typed.find_first_of("0123456789") != std::string::npos;
        if (!is_number)
        {
            return std::nullopt;
        }
        char* end = nullptr;
        const double number = std::strtod(typed.c_str(), &end);
        std::string rest = trimmed(end);
        if (end == typed.c_str() || !std::isfinite(number))
        {
            return std::nullopt;
        }
        // The start of a unit counts as the unit, so "250 m" of a time in ms is no thousandth.
        if (rest.size() <= unit.size() && lowered(unit.substr(0, rest.size())) == lowered(rest))
        {
            return number;
        }
        if (!unit.empty() && ends_with(rest, unit))
        {
            rest = trimmed(rest.substr(0, rest.size() - unit.size()));
        }
        const double size = size_of(rest.front());
        const std::optional<double> fraction = fraction_in(rest.substr(1));
        if (size == 0.0 || !fraction.has_value())
        {
            return std::nullopt;
        }
        return (number + std::copysign(*fraction, number)) * size;
    }

    std::string value_text(const SushiDSP::ParameterDescriptor& param, float value)
    {
        char text[40];
        if (param.kind == SushiDSP::ParamKind::Boolean)
        {
            return value >= 0.5f ? "on" : "off";
        }
        if (param.kind == SushiDSP::ParamKind::Choice)
        {
            const int step = static_cast<int>(value - param.min + 0.5f);
            if (param.choice_names != nullptr)
            {
                return param.choice_names[step];
            }
            std::snprintf(text, sizeof(text), "%d", step + 1);
        }
        else if (is_plain(param))
        {
            std::snprintf(text, sizeof(text), "%.1f", static_cast<double>(value) * 10.0);
        }
        else if (std::strcmp(param.unit, "m") == 0)
        {
            std::snprintf(text, sizeof(text), "%.2f m", static_cast<double>(value));
        }
        else
        {
            const char* const form =
                param.kind == SushiDSP::ParamKind::Decibel ? "%+.1f %s" : "%.1f %s";
            std::snprintf(text, sizeof(text), form, static_cast<double>(value), param.unit);
        }
        return trimmed(text);
    }

    std::optional<float> typed_value(const SushiDSP::ParameterDescriptor& param,
                                     const std::string& text)
    {
        const std::optional<double> number = number_in(text, param.unit);
        if (!number.has_value() || param.kind == SushiDSP::ParamKind::Boolean ||
            param.kind == SushiDSP::ParamKind::Choice)
        {
            return std::nullopt;
        }
        const double value = is_plain(param) ? *number / 10.0 : *number;
        return static_cast<float>(std::clamp(value, static_cast<double>(param.min),
                                             static_cast<double>(param.max)));
    }

    std::string pan_text(const SushiDSP::ParameterDescriptor&, float value)
    {
        const int percent = static_cast<int>(100.0f * std::fabs(value) + 0.5f);
        return percent == 0 ? "C" : std::to_string(percent) + (value < 0.0f ? " L" : " R");
    }

    std::optional<float> typed_pan(const SushiDSP::ParameterDescriptor& param,
                                   const std::string& text)
    {
        std::string typed = trimmed(text);
        if (lowered(typed) == "c")
        {
            return 0.0f;
        }
        const bool is_left = ends_with(typed, "l");
        if (is_left || ends_with(typed, "r"))
        {
            typed.pop_back();
        }
        const std::optional<double> number = number_in(typed, "%");
        if (!number.has_value())
        {
            return std::nullopt;
        }
        const double balance = (is_left ? -std::fabs(*number) : *number) / 100.0;
        return static_cast<float>(std::clamp(balance, static_cast<double>(param.min),
                                             static_cast<double>(param.max)));
    }
} // namespace ui
