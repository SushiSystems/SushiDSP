/**************************************************************************/
/* base64.cpp                                                             */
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
 * @file base64.cpp
 * @brief Implements how bytes are written into a text file.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/io/base64.hpp>

#include <cstddef>
#include <cstdint>

namespace SushiDSP
{
    namespace
    {
        constexpr char K_ALPHABET[] =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

        /// @brief Returns a letter's six bits, or -1 for one the alphabet lacks.
        int bits_of(char letter)
        {
            if (letter >= 'A' && letter <= 'Z')
            {
                return letter - 'A';
            }
            if (letter >= 'a' && letter <= 'z')
            {
                return letter - 'a' + 26;
            }
            if (letter >= '0' && letter <= '9')
            {
                return letter - '0' + 52;
            }
            return letter == '+' ? 62 : letter == '/' ? 63 : -1;
        }
    } // namespace

    std::string base64_of(const std::string& bytes)
    {
        std::string text;
        text.reserve((bytes.size() + 2) / 3 * 4);
        for (std::size_t first = 0; first < bytes.size(); first += 3)
        {
            const std::size_t held = std::min<std::size_t>(3, bytes.size() - first);
            std::uint32_t group = 0;
            for (std::size_t byte = 0; byte < 3; ++byte)
            {
                group = group << 8 |
                        (byte < held ? static_cast<unsigned char>(bytes[first + byte]) : 0u);
            }
            for (std::size_t letter = 0; letter < 4; ++letter)
            {
                text.push_back(letter <= held ? K_ALPHABET[group >> (18 - 6 * letter) & 63u] : '=');
            }
        }
        return text;
    }

    std::optional<std::string> bytes_of_base64(const std::string& text)
    {
        if (text.size() % 4 != 0)
        {
            return std::nullopt;
        }
        std::size_t padding = 0;
        while (padding < 2 && padding < text.size() && text[text.size() - 1 - padding] == '=')
        {
            ++padding;
        }
        std::string bytes;
        bytes.reserve(text.size() / 4 * 3);
        std::uint32_t group = 0;
        for (std::size_t place = 0; place < text.size(); ++place)
        {
            const bool padded = place + padding >= text.size();
            const int bits = padded ? 0 : bits_of(text[place]);
            if (bits < 0)
            {
                return std::nullopt;
            }
            group = group << 6 | static_cast<std::uint32_t>(bits);
            if (place % 4 == 3)
            {
                bytes.push_back(static_cast<char>(group >> 16 & 255u));
                bytes.push_back(static_cast<char>(group >> 8 & 255u));
                bytes.push_back(static_cast<char>(group & 255u));
                group = 0;
            }
        }
        bytes.resize(bytes.size() - padding);
        return bytes;
    }
} // namespace SushiDSP
