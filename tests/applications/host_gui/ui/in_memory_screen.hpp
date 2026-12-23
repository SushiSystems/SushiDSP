/**************************************************************************/
/* in_memory_screen.hpp                                                   */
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
 * @file in_memory_screen.hpp
 * @brief Draws a view without a window and works it with a pointer and a keyboard.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"
#include "ui/theme.hpp"

namespace TestSupport
{
    /// @brief Draws a view into ImGui's draw lists, one pixel a design unit, and hands it the
    /// pointer and the keyboard. A case works a view as a person does and reads the texts it shows.
    class InMemoryScreen
    {
        public:
            /// @brief Draws what a case is about, inside a window that fills the screen.
            using View = std::function<void(const ui::Canvas& canvas)>;

            /// @brief Names what a view is drawn in.
            enum class Frame
            {
                Window, ///< A window of the screen's, which fills it.
                None    ///< Nothing; the view opens its own windows.
            };

            /// @brief Holds the size a view is drawn for unless a case gives another.
            static constexpr ui::Vec2 K_SIZE{1440.0f, 900.0f};

            /// @brief Opens a screen in the dark look and draws the view once.
            explicit InMemoryScreen(View view, ui::Vec2 size = K_SIZE,
                                    Frame frame = Frame::Window)
                : view_(std::move(view)), frame_(frame),
                  context_(ImGui::CreateContext(&shared_fonts()))
            {
                ImGui::SetCurrentContext(context_);
                ImGuiIO& io = ImGui::GetIO();
                io.IniFilename = nullptr;
                io.LogFilename = nullptr;
                io.DisplaySize = ImVec2(size.x, size.y);
                io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset;
                ui::set_theme(ui::ThemeKind::Urushi);
                ui::apply_theme(1.0f);
                show();
            }

            ~InMemoryScreen()
            {
                ImGui::DestroyContext(context_);
                ui::set_theme(ui::ThemeKind::Urushi);
            }

            InMemoryScreen(const InMemoryScreen&) = delete;
            InMemoryScreen& operator=(const InMemoryScreen&) = delete;
            InMemoryScreen(InMemoryScreen&&) = delete;
            InMemoryScreen& operator=(InMemoryScreen&&) = delete;

            /// @brief Draws three frames: a menu is measured in its first one and seen after it.
            void show()
            {
                frame();
                frame();
                frame();
            }

            /// @brief Draws a frame that many seconds after the one before it.
            void wait(float seconds)
            {
                frame(seconds);
            }

            /// @brief Moves the pointer to a point and leaves it there.
            void point(ui::Vec2 at)
            {
                ImGui::GetIO().AddMousePosEvent(at.x, at.y);
                frame();
            }

            /// @brief Presses and releases a button at a point.
            void click(ui::Vec2 at, ImGuiMouseButton button = ImGuiMouseButton_Left)
            {
                point(at);
                push(button);
                show();
                // A second click right after this one would count as a double click.
                wait(1.0f);
            }

            /// @brief Clicks the middle of a text on the screen; fails when it is not there.
            void click(const std::string& text, ImGuiMouseButton button = ImGuiMouseButton_Left)
            {
                click(place_of(text), button);
            }

            /// @brief Clicks twice at a point.
            void double_click(ui::Vec2 at)
            {
                point(at);
                push(ImGuiMouseButton_Left);
                push(ImGuiMouseButton_Left);
                show();
                wait(1.0f);
            }

            /// @brief Takes hold at one point and lets go at another.
            void drag(ui::Vec2 from, ui::Vec2 to, ImGuiMouseButton button = ImGuiMouseButton_Left)
            {
                point(from);
                ImGui::GetIO().AddMouseButtonEvent(button, true);
                frame();
                point({0.5f * (from.x + to.x), 0.5f * (from.y + to.y)});
                point(to);
                frame();
                ImGui::GetIO().AddMouseButtonEvent(button, false);
                show();
                wait(1.0f);
            }

            /// @brief Turns the wheel over a point; a positive notch turns it away from the hand.
            void turn_wheel(ui::Vec2 at, float notches)
            {
                point(at);
                ImGui::GetIO().AddMouseWheelEvent(0.0f, notches);
                show();
            }

            /// @brief Types a text into the field that has the keyboard.
            void type(const std::string& text)
            {
                ImGui::GetIO().AddInputCharactersUTF8(text.c_str());
                show();
            }

            /// @brief Presses and releases a key.
            void press(ImGuiKey key)
            {
                ImGui::GetIO().AddKeyEvent(key, true);
                frame();
                ImGui::GetIO().AddKeyEvent(key, false);
                show();
            }

            /// @brief Holds a key, such as Control, until it is released.
            void hold(ImGuiKey key)
            {
                ImGui::GetIO().AddKeyEvent(key, true);
                frame();
            }

            /// @brief Lets go of a key that was held.
            void release(ImGuiKey key)
            {
                ImGui::GetIO().AddKeyEvent(key, false);
                frame();
            }

            /// @brief Tells whether a text is on the screen. Spaces are not compared.
            bool shows(const std::string& text) const
            {
                const Reading reading = read();
                return reading.letters.find(without_spaces(text)) != std::string::npos;
            }

            /// @brief Returns the middle of a text on the screen, of the topmost when it stands
            /// there more than once; fails when it is not there.
            ui::Vec2 place_of(const std::string& text) const
            {
                const Reading reading = read();
                const std::string wanted = without_spaces(text);
                const std::size_t at = reading.letters.rfind(wanted);
                EXPECT_NE(at, std::string::npos) << "the screen does not show '" << text << "'";
                if (at == std::string::npos)
                {
                    return {-1.0f, -1.0f};
                }
                const ui::Vec2 first = reading.places[at];
                const ui::Vec2 last = reading.places[at + wanted.size() - 1];
                return {0.5f * (first.x + last.x), 0.5f * (first.y + last.y)};
            }

            /// @brief Tells whether any triangle of the last frame has a corner of a colour.
            bool paints(ui::Color color) const
            {
                const ImU32 wanted = ui::to_imu32(color);
                const auto has_it = [wanted](const ImDrawVert& corner)
                {
                    return corner.col == wanted;
                };
                const ImVector<ImDrawList*>& lists = ImGui::GetDrawData()->CmdLists;
                return std::any_of(lists.begin(), lists.end(),
                                   [&has_it](const ImDrawList* list)
                                   {
                                       return std::any_of(list->VtxBuffer.begin(),
                                                          list->VtxBuffer.end(), has_it);
                                   });
            }

            /// @brief Counts the triangles of the last frame.
            int triangles() const
            {
                return ImGui::GetDrawData()->TotalIdxCount / 3;
            }

        private:
            /// @brief Holds the letters of the last frame, in drawing order, and their middles.
            struct Reading
            {
                    std::string letters;          ///< Holds the letters.
                    std::vector<ui::Vec2> places; ///< Holds the middle of each.
            };

            /// @brief Returns the built-in font, baked once for every screen.
            static ImFontAtlas& shared_fonts()
            {
                static ImFontAtlas atlas;
                if (!atlas.IsBuilt())
                {
                    atlas.AddFontDefault();
                    atlas.Build();
                }
                return atlas;
            }

            /// @brief Returns the letter each glyph's corner in the atlas belongs to.
            static const std::map<std::pair<float, float>, char>& shared_glyphs()
            {
                static const std::map<std::pair<float, float>, char> K_GLYPHS = []
                {
                    std::map<std::pair<float, float>, char> glyphs;
                    for (const ImFontGlyph& glyph : shared_fonts().Fonts[0]->Glyphs)
                    {
                        if (glyph.Visible != 0)
                        {
                            glyphs[{glyph.U0, glyph.V0}] = static_cast<char>(glyph.Codepoint);
                        }
                    }
                    return glyphs;
                }();
                return K_GLYPHS;
            }

            /// @brief Returns a text without its spaces, which draw nothing.
            static std::string without_spaces(std::string text)
            {
                text.erase(std::remove(text.begin(), text.end(), ' '), text.end());
                return text;
            }

            /// @brief Draws one frame.
            void frame(float seconds = 1.0f / 60.0f)
            {
                ImGui::GetIO().DeltaTime = seconds;
                ImGui::NewFrame();
                if (frame_ == Frame::None)
                {
                    view_(ui::Canvas(ImGui::GetBackgroundDrawList(), ImVec2(0.0f, 0.0f), 1.0f));
                    ImGui::Render();
                    return;
                }
                ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
                ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
                ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
                ImGui::Begin("screen", nullptr,
                             ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                 ImGuiWindowFlags_NoSavedSettings |
                                 ImGuiWindowFlags_NoBringToFrontOnFocus);
                ImGui::PopStyleVar(2);
                view_(ui::Canvas(ImGui::GetWindowDrawList(), ImVec2(0.0f, 0.0f), 1.0f));
                ImGui::End();
                ImGui::Render();
            }

            /// @brief Presses and releases a button where the pointer is.
            void push(ImGuiMouseButton button)
            {
                ImGui::GetIO().AddMouseButtonEvent(button, true);
                frame();
                ImGui::GetIO().AddMouseButtonEvent(button, false);
                frame();
            }

            /// @brief Reads the letters back from the last frame's triangles.
            Reading read() const
            {
                Reading reading;
                const std::map<std::pair<float, float>, char>& glyphs = shared_glyphs();
                for (const ImDrawList* list : ImGui::GetDrawData()->CmdLists)
                {
                    for (const ImDrawCmd& command : list->CmdBuffer)
                    {
                        // A glyph is two triangles, and the first holds its corners 0, 1 and 2.
                        for (unsigned int index = 0; index + 2 < command.ElemCount; index += 3)
                        {
                            const ImDrawVert* corners =
                                list->VtxBuffer.Data + command.VtxOffset;
                            const ImDrawIdx* triangle =
                                list->IdxBuffer.Data + command.IdxOffset + index;
                            const ImDrawVert& low = corners[triangle[0]];
                            const ImDrawVert& high = corners[triangle[2]];
                            const auto glyph = glyphs.find({low.uv.x, low.uv.y});
                            if (glyph == glyphs.end() || triangle[2] != triangle[0] + 2)
                            {
                                continue;
                            }
                            reading.letters.push_back(glyph->second);
                            reading.places.push_back({0.5f * (low.pos.x + high.pos.x),
                                                      0.5f * (low.pos.y + high.pos.y)});
                        }
                    }
                }
                return reading;
            }

            View view_;
            Frame frame_;
            ImGuiContext* context_;
    };
} // namespace TestSupport
