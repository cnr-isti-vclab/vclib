// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifdef VCLIB_RENDER_BACKEND_OPENGL2

#include <vclib/glfw/application.h>
#include <vclib/glfw/detail/context_restorer.h>

#include <map>

namespace vcl::glfw::detail {

namespace {

// a new id for each window, also when it reuses the address of a destroyed one
std::uint64_t sNextWindowId = 1;

std::map<GLFWwindow*, std::uint64_t>& liveWindowIds()
{
    static std::map<GLFWwindow*, std::uint64_t> ids;
    return ids;
}

} // namespace

GLFWwindow* createContextWindow(
    int         width,
    int         height,
    const char* title,
    GLFWwindow* share)
{
    GLFWwindow* window = glfwCreateWindow(width, height, title, nullptr, share);
    if (window)
        liveWindowIds()[window] = sNextWindowId++;
    return window;
}

void destroyContextWindow(GLFWwindow* window)
{
    liveWindowIds().erase(window);
    glfwDestroyWindow(window);
}

ContextRestorer::ContextRestorer() : mPrevious(glfwGetCurrentContext())
{
    auto it   = liveWindowIds().find(mPrevious);
    mWindowId = it != liveWindowIds().end() ? it->second : 0;
}

ContextRestorer::~ContextRestorer()
{
    // destroying the application terminated GLFW: no context is current
    if (!Application::instance())
        return;
    auto       it    = liveWindowIds().find(mPrevious);
    const bool alive = it != liveWindowIds().end() && it->second == mWindowId;
    glfwMakeContextCurrent(alive ? mPrevious : nullptr);
}

} // namespace vcl::glfw::detail

#endif // VCLIB_RENDER_BACKEND_OPENGL2
