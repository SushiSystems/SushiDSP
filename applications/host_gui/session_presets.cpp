/**************************************************************************/
/* session_presets.cpp                                                    */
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
 * @file session_presets.cpp
 * @brief Implements the presets of a session's selected track.
 * @author Mustafa Garip & Sushi Systems
 */

#include "session_presets.hpp"

#include "session_file.hpp"

SessionPresets::SessionPresets(Session& session, SushiDSP::host::TextFiles& files)
    : session_(session), files_(files)
{

}

std::string SessionPresets::path() const
{
    return session_.preset_path(session_.selected());
}

bool SessionPresets::load(const std::string& path, std::string& error_out)
{
    return load_track_rig(session_, session_.selected(), path, error_out, files_);
}

bool SessionPresets::save(const std::string& path, std::string& error_out)
{
    return save_track_rig(session_, session_.selected(), path, error_out, files_);
}
