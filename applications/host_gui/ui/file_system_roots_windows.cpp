/**************************************************************************/
/* file_system_roots_windows.cpp                                          */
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
 * @file file_system_roots_windows.cpp
 * @brief Lists the drives of a Windows machine.
 * @author Mustafa Garip
 */

#include "ui/file_system_roots.hpp"

#include <cstdint>

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace ui
{
    std::vector<std::string> file_system_roots()
    {
        constexpr int K_LETTERS = 26;
        const std::uint32_t drives = GetLogicalDrives();
        std::vector<std::string> roots;
        for (int letter = 0; letter < K_LETTERS; ++letter)
        {
            if (((drives >> letter) & 1u) != 0u)
            {
                roots.push_back(std::string(1, static_cast<char>('A' + letter)) + ":/");
            }
        }
        return roots;
    }
} // namespace ui
