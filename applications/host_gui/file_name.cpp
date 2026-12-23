/**************************************************************************/
/* file_name.cpp                                                          */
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
 * @file file_name.cpp
 * @brief Implements how a file is named on the screen.
 * @author Mustafa Garip & Sushi Systems
 */

#include "file_name.hpp"

#include <cstddef>

std::string file_name_of(const std::string& path)
{
    const std::size_t cut = path.find_last_of("/\\");
    return cut == std::string::npos ? path : path.substr(cut + 1);
}

std::string file_stem_of(const std::string& path)
{
    const std::string name = file_name_of(path);
    const std::size_t dot = name.rfind('.');
    // A name that begins with its only dot has no extension.
    return dot == std::string::npos || dot == 0 ? name : name.substr(0, dot);
}

std::string path_in(const std::string& folder, const std::string& name)
{
    const bool is_closed = folder.empty() || folder.back() == '/' || folder.back() == '\\';
    return is_closed ? folder + name : folder + '/' + name;
}
