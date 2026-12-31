/**************************************************************************/
/* speaker_name.cpp                                                       */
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
 * @file speaker_name.cpp
 * @brief Implements what a speaker of a computed cabinet is called on screen.
 * @author Mustafa Garip
 */

#include "ui/speaker_name.hpp"

#include <SushiDSP/nodes/cabinet/speaker_model.hpp>

#include "file_name.hpp"

namespace ui
{
    std::string name_of(const SushiDSP::CabinetSpeaker& speaker)
    {
        if (!speaker.file.empty())
        {
            return file_stem_of(speaker.file);
        }
        const SushiDSP::SpeakerModel* const model = SushiDSP::find_speaker_model(speaker.model);
        return model != nullptr ? model->name : speaker.model;
    }
} // namespace ui
