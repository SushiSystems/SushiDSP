/**************************************************************************/
/* network_path.cpp                                                       */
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
 * @file network_path.cpp
 * @brief Implements the reading of the computer out of a path.
 * @author Mustafa Garip & Sushi Systems
 */

#include "network_path.hpp"

#include <algorithm>
#include <cctype>

namespace
{
    /// @brief Reports whether a text begins with another.
    bool begins_with(const std::string& text, const std::string& start)
    {
        return text.compare(0, start.size(), start) == 0;
    }
} // namespace

std::string computer_of(const std::string& path)
{
    std::string plain = path;
    std::transform(plain.begin(), plain.end(), plain.begin(),
                   [](unsigned char letter)
                   {
                       return letter == '\\' ? '/' : static_cast<char>(std::tolower(letter));
                   });
    // Windows takes "\??\" for "\\?\".
    if (begins_with(plain, "/??/"))
    {
        plain.replace(0, 4, "//?/");
    }
    if (begins_with(plain, "//?/unc/") || begins_with(plain, "//./unc/"))
    {
        plain.replace(0, 8, "//");
    }
    if (!begins_with(plain, "//"))
    {
        return std::string();
    }
    // Windows resolves "\\.\UNC\one\..\two" to the computer "two".
    if (plain.find("/..") != std::string::npos)
    {
        return K_NO_COMPUTER;
    }
    const std::string name = plain.substr(2, plain.find('/', 2) - 2);
    return name.empty() || name == "." || name == "?" ? K_NO_COMPUTER : name;
}
