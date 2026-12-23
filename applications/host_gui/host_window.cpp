/**************************************************************************/
/* host_window.cpp                                                        */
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
 * @file host_window.cpp
 * @brief Implements the desktop window over GLFW, OpenGL and ImGui.
 * @author Mustafa Garip & Sushi Systems
 */

#include "host_window.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include "ui/fonts.hpp"
#include "ui/theme.hpp"

namespace
{
    /// @brief Holds the size the GUI is designed at, in design units.
    constexpr float K_DESIGN_WIDTH = 1440.0f;
    constexpr float K_DESIGN_HEIGHT = 900.0f;

    /// @brief Holds the smallest and the largest scale the GUI is drawn at.
    constexpr float K_MIN_SCALE = 0.7f;
    constexpr float K_MAX_SCALE = 3.0f;

    /// @brief Holds how long a new size rests before the fonts are baked for it, in seconds.
    constexpr double K_REST_S = 0.2;

    /// @brief Queues the files dropped on a window, at framebuffer pixels. GLFW calls it outside
    /// the ImGui frame.
    void queue_files(GLFWwindow* window, int count, const char** paths)
    {
        auto* queue = static_cast<SushiDSP::host::FileDropQueue*>(glfwGetWindowUserPointer(window));
        double x = 0.0;
        double y = 0.0;
        int window_w = 0;
        int window_h = 0;
        int frame_w = 0;
        int frame_h = 0;
        glfwGetCursorPos(window, &x, &y);
        glfwGetWindowSize(window, &window_w, &window_h);
        glfwGetFramebufferSize(window, &frame_w, &frame_h);
        if (window_w > 0 && window_h > 0)
        {
            x *= static_cast<double>(frame_w) / static_cast<double>(window_w);
            y *= static_cast<double>(frame_h) / static_cast<double>(window_h);
        }
        for (int index = 0; index < count; ++index)
        {
            queue->push(paths[index], x, y);
        }
    }
} // namespace

struct HostWindow::Native
{
        GLFWwindow* window = nullptr; ///< Holds GLFW's window.
};

HostWindow::HostWindow(const std::string& title, std::string font_folder)
    : font_folder_(std::move(font_folder)), native_(std::make_unique<Native>())
{
    if (!glfwInit())
    {
        throw std::runtime_error("GLFW did not start");
    }
    glfwWindowHint(GLFW_SAMPLES, 4);
    native_->window =
        glfwCreateWindow(static_cast<int>(K_DESIGN_WIDTH), static_cast<int>(K_DESIGN_HEIGHT),
                         title.c_str(), nullptr, nullptr);
    if (native_->window == nullptr)
    {
        glfwTerminate();
        throw std::runtime_error("the window could not be opened");
    }
    glfwSetWindowSizeLimits(native_->window, static_cast<int>(K_DESIGN_WIDTH * K_MIN_SCALE),
                            static_cast<int>(K_DESIGN_HEIGHT * K_MIN_SCALE), GLFW_DONT_CARE,
                            GLFW_DONT_CARE);
    glfwMakeContextCurrent(native_->window);
    glfwSwapInterval(1);
    glfwSetWindowUserPointer(native_->window, &drops_);
    glfwSetDropCallback(native_->window, queue_files);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(native_->window, true);
    ImGui_ImplOpenGL3_Init("#version 130");
}

HostWindow::~HostWindow()
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(native_->window);
    glfwTerminate();
}

void HostWindow::follow_size()
{
    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(native_->window, &width, &height);
    const ui::Vec2 size{static_cast<float>(width), static_cast<float>(height)};
    if (size.x != size_.x || size.y != size_.y)
    {
        size_ = size;
        resized_at_ = glfwGetTime();
    }
    scale_ = std::clamp(std::min(size.x / K_DESIGN_WIDTH, size.y / K_DESIGN_HEIGHT), K_MIN_SCALE,
                        K_MAX_SCALE);
    const bool first = applied_scale_ <= 0.0f;
    const bool rests = glfwGetTime() - resized_at_ > K_REST_S;
    const bool resized = std::fabs(scale_ - applied_scale_) > 0.01f && (first || rests);
    const int theme = static_cast<int>(ui::theme());
    if (resized)
    {
        ui::load_fonts(font_folder_, scale_);
        ImGui_ImplOpenGL3_DestroyFontsTexture();
        ImGui_ImplOpenGL3_CreateFontsTexture();
    }
    if (resized || theme != applied_theme_)
    {
        applied_scale_ = resized ? scale_ : applied_scale_;
        applied_theme_ = theme;
        ui::apply_theme(applied_scale_);
    }
}

void HostWindow::begin_frame()
{
    glfwPollEvents();
    follow_size();
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

bool HostWindow::take_close_request()
{
    const bool is_asked = glfwWindowShouldClose(native_->window) != 0;
    glfwSetWindowShouldClose(native_->window, GLFW_FALSE);
    return is_asked;
}

void HostWindow::end_frame()
{
    ImGui::Render();
    glViewport(0, 0, static_cast<int>(size_.x), static_cast<int>(size_.y));
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    glfwSwapBuffers(native_->window);
}

ui::Vec2 HostWindow::size() const noexcept
{
    return size_;
}

float HostWindow::scale() const noexcept
{
    return scale_;
}

void HostWindow::take_drops(std::vector<SushiDSP::host::FileDrop>& drops_out)
{
    drops_.drain(drops_out);
}
