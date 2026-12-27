/**************************************************************************/
/* program_description.cpp                                                */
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
 * @file program_description.cpp
 * @brief Implements what a program tells about itself, and what of it is refused.
 * @author Mustafa Garip
 */

#include "program_description.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string_view>
#include <utility>

#include <SushiDSP/session/gear_runtime/program_abi.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Asks a program its questions, and remembers whether every one was answered.
        class Interview
        {
            public:
                /// @param program Outlives this interview.
                explicit Interview(ProgramInstance& program) : program_(program)
                {
                    program_.allow(K_PREPARING_EPOCHS);
                }

                /// @brief Asks for a whole number; 0 when the program broke off.
                std::int32_t number(ProgramFunction question)
                {
                    ProgramValues values{};
                    return ask(question, values) ? values[0].i32 : 0;
                }

                /// @brief Asks for one of a knob's values.
                float value(std::int32_t knob, ProgramAbi::KnobValue field)
                {
                    ProgramValues values{};
                    values[0].i32 = knob;
                    values[1].i32 = static_cast<std::int32_t>(field);
                    return ask(ProgramFunction::KnobValue, values) ? values[0].f32 : 0.0f;
                }

                /// @brief Asks for one of a knob's texts; one longer than allowed comes cut, a byte
                /// too long.
                std::string text(std::int32_t knob, ProgramAbi::KnobText field)
                {
                    ProgramValues values{};
                    values[0].i32 = knob;
                    values[1].i32 = static_cast<std::int32_t>(field);
                    std::string text;
                    if (!ask(ProgramFunction::KnobText, values))
                    {
                        return text;
                    }
                    const std::uint32_t address = static_cast<std::uint32_t>(values[0].i32);
                    for (std::uint32_t place = 0; place <= ProgramAbi::K_MOST_TEXT_BYTES; ++place)
                    {
                        const std::uint8_t* letter = program_.memory_at(address + place, 1);
                        if (letter == nullptr || *letter == 0)
                        {
                            break;
                        }
                        text += static_cast<char>(*letter);
                    }
                    return text;
                }

                /// @brief Tells whether the program answered every question so far.
                bool answered() const
                {
                    return answered_;
                }

            private:
                /// @brief Calls a function, unless the program broke off before.
                bool ask(ProgramFunction question, ProgramValues& values)
                {
                    answered_ = answered_ && program_.call(question, values);
                    return answered_;
                }

                ProgramInstance& program_;
                bool answered_ = true;
        };

        /// @brief Returns the first thing of the interface a module lacks, or "".
        std::string missing_from(const ProgramModule& module)
        {
            for (std::size_t function = 0; function < K_PROGRAM_FUNCTIONS.size(); ++function)
            {
                if (!module.offers(static_cast<ProgramFunction>(function)))
                {
                    return K_PROGRAM_FUNCTIONS[function].name;
                }
            }
            return module.offers_memory() ? "" : "memory";
        }

        /// @brief Tells whether a text is a name in snake_case.
        bool is_id(std::string_view text)
        {
            return !text.empty() && text.size() <= ProgramAbi::K_MOST_TEXT_BYTES &&
                   text.front() >= 'a' && text.front() <= 'z' &&
                   std::all_of(text.begin(), text.end(),
                               [](char letter)
                               {
                                   return (letter >= 'a' && letter <= 'z') ||
                                          (letter >= '0' && letter <= '9') || letter == '_';
                               });
        }

        /// @brief Tells whether a text fits a panel: short, and on one line.
        bool is_caption(std::string_view text)
        {
            return text.size() <= ProgramAbi::K_MOST_TEXT_BYTES &&
                   std::none_of(text.begin(), text.end(),
                                [](char letter)
                                {
                                    const unsigned char byte = static_cast<unsigned char>(letter);
                                    return byte < 0x20 || byte == 0x7f;
                                });
        }

        /// @brief Tells whether a knob's ends and its start are in order.
        bool is_range(const ProgramKnob& knob)
        {
            return std::isfinite(knob.lowest) && std::isfinite(knob.highest) &&
                   knob.lowest < knob.highest && knob.default_value >= knob.lowest &&
                   knob.default_value <= knob.highest;
        }

        /// @brief Returns what is wrong with a knob, or "".
        std::string fault_of(const ProgramKnob& knob, const std::vector<ProgramKnob>& others)
        {
            if (!is_id(knob.id))
            {
                return "has an id that is not a short name in snake_case";
            }
            if (std::any_of(others.begin(), others.end(),
                            [&knob](const ProgramKnob& other)
                            {
                                return other.id == knob.id;
                            }))
            {
                return "has the id of another, " + knob.id;
            }
            if (!is_caption(knob.label) || !is_caption(knob.unit))
            {
                return "has a label or a unit that does not fit a panel";
            }
            return is_range(knob) ? "" : "has ends or a start that are out of order";
        }

        /// @brief Asks for everything about one knob.
        ProgramKnob knob_at(Interview& interview, std::int32_t knob)
        {
            using ProgramAbi::KnobText;
            using ProgramAbi::KnobValue;
            ProgramKnob told;
            told.id = interview.text(knob, KnobText::Id);
            told.label = interview.text(knob, KnobText::Label);
            told.unit = interview.text(knob, KnobText::Unit);
            told.lowest = interview.value(knob, KnobValue::Lowest);
            told.highest = interview.value(knob, KnobValue::Highest);
            told.default_value = interview.value(knob, KnobValue::Start);
            return told;
        }

        /// @brief Returns why a program is not one of this interface, or "".
        std::string refusal_of(const ProgramModule& module, Interview& interview)
        {
            if (!module.offers(ProgramFunction::Abi))
            {
                return "it is no program for SushiDSP: it does not export sushidsp_abi.";
            }
            const std::int32_t version = interview.number(ProgramFunction::Abi);
            if (interview.answered() && version != ProgramAbi::K_VERSION)
            {
                return "it was made for version " + std::to_string(version) +
                       " of the interface, and this SushiDSP runs version " +
                       std::to_string(ProgramAbi::K_VERSION) + ".";
            }
            const std::string missing = missing_from(module);
            return missing.empty() ? "" : "it does not export " + missing + " as it has to.";
        }
    } // namespace

    std::optional<ProgramDescription> describe_program(ProgramInstance& program,
                                                       std::string& reason_out)
    {
        Interview interview(program);
        reason_out = refusal_of(program.module(), interview);
        if (!reason_out.empty())
        {
            return std::nullopt;
        }
        ProgramDescription told;
        const std::int32_t rate = interview.number(ProgramFunction::Oversampling);
        const std::int32_t knobs = interview.number(ProgramFunction::KnobCount);
        if (interview.answered() && rate != 1 && rate != 4 && rate != 8)
        {
            reason_out = "it wants to run at " + std::to_string(rate) +
                         " times the rate, and only 1, 4 and 8 are offered.";
            return std::nullopt;
        }
        if (knobs < 0 || knobs > ProgramAbi::K_MOST_KNOBS)
        {
            reason_out = "it has " + std::to_string(knobs) + " knobs, and " +
                         std::to_string(ProgramAbi::K_MOST_KNOBS) + " are the most.";
            return std::nullopt;
        }
        for (std::int32_t place = 0; place < knobs && interview.answered(); ++place)
        {
            ProgramKnob knob = knob_at(interview, place);
            const std::string fault = fault_of(knob, told.knobs);
            if (interview.answered() && !fault.empty())
            {
                reason_out = "its knob " + std::to_string(place + 1) + " " + fault + ".";
                return std::nullopt;
            }
            told.knobs.push_back(std::move(knob));
        }
        if (!interview.answered())
        {
            reason_out = "it broke off while it was read: " + program.failure() + ".";
            return std::nullopt;
        }
        told.oversampling = static_cast<std::uint32_t>(rate);
        return told;
    }
} // namespace SushiDSP
