// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_GLFW_DETAIL_CONTEXT_RESTORER_H
#define VCL_GLFW_DETAIL_CONTEXT_RESTORER_H

// Only the OpenGL2 backend creates GLFW windows with an OpenGL context: these
// declarations, like their definitions, exist only there.
#ifdef VCLIB_RENDER_BACKEND_OPENGL2

#include <GLFW/glfw3.h>

#include <cstdint>

namespace vcl::glfw::detail {

// Create and destroy the VCLib windows with an OpenGL context (the hidden share
// window included), recording which ones are alive. Main thread only.
GLFWwindow* createContextWindow(
    int         width,
    int         height,
    const char* title,
    GLFWwindow* share);
void destroyContextWindow(GLFWwindow* window);

// Makes the context that was current at its construction current again at its
// destruction, also when an exception is thrown, if it belongs to a VCLib
// window that is still alive (even if GLFW gave the address of a destroyed
// window to a new one). Otherwise, no context is left current.
class ContextRestorer
{
    GLFWwindow*   mPrevious;
    std::uint64_t mWindowId; // 0 if mPrevious is not a VCLib window

public:
    ContextRestorer();
    ~ContextRestorer();

    ContextRestorer(const ContextRestorer&)            = delete;
    ContextRestorer& operator=(const ContextRestorer&) = delete;
};

} // namespace vcl::glfw::detail

#endif // VCLIB_RENDER_BACKEND_OPENGL2

#endif // VCL_GLFW_DETAIL_CONTEXT_RESTORER_H
