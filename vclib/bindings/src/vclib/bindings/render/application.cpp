// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bindings/render/application.h>
#include <vclib/render/application.h>

#ifdef VCLIB_RENDER_BACKEND_BGFX
#include <vclib/bgfx/context.h>
#endif

#include <pybind11/stl.h>

#include <stdexcept>
#include <string>
#include <vector>

namespace vcl::bind {

struct ApplicationState
{
    int                          argc;
    std::vector<std::string>     args_str;
    std::vector<char*>           argv;
    std::unique_ptr<Application> app;

    explicit ApplicationState(const std::vector<std::string>& args) :
            args_str(args)
    {
        argc = args_str.size();
        for (auto& arg : args_str) {
            argv.push_back(arg.data());
        }
        argv.push_back(nullptr);

        app = std::make_unique<Application>(argc, argv.data());
    }
};

struct RenderContextState
{
    std::unique_ptr<ApplicationState> appState;

    ~RenderContextState()
    {
        if (appState) {
            // ~Application() shuts down Context before tearing down the
            // underlying windowing system (QApplication / GLFW).
            appState.reset();
        }
#ifdef VCLIB_RENDER_BACKEND_BGFX
        else if (vcl::Context::isInitialized()) {
            // Pure headless mode (no Application was created).
            vcl::Context::shutdown();
        }
#endif
    }
};

namespace {

std::weak_ptr<RenderContextState>   gRenderContextState;
std::shared_ptr<RenderContextState> gModuleHeadlessLease;
bool                                gShuttingDown = false;

} // namespace

std::shared_ptr<RenderContextState> acquireRenderContextState()
{
    auto state = gRenderContextState.lock();
    if (!state) {
        state               = std::make_shared<RenderContextState>();
        gRenderContextState = state;
    }

    // In headless mode (no Application), hold a module-level lease so the
    // context stays warm across sequential viewers/tests until interpreter
    // shutdown.
    if (!state->appState && !gShuttingDown) {
        gModuleHeadlessLease = state;
    }

    return state;
}

std::shared_ptr<RenderContextState> currentApplicationContextState()
{
    auto state = gRenderContextState.lock();
    if (state && state->appState) {
        return state;
    }
    return nullptr;
}

void releaseModuleContextLease()
{
    gShuttingDown = true;
    gModuleHeadlessLease.reset();
}

// ApplicationWrapper is needed to manage the lifetime of argc, args_str, and
// argv. QApplication (used under the hood by vcl::Application) expects argc to
// be passed by reference and both argc and argv must remain valid for the
// entire application duration.
struct ApplicationWrapper
{
    std::shared_ptr<RenderContextState> state;

    explicit ApplicationWrapper(const std::vector<std::string>& args)
    {
        auto current = gRenderContextState.lock();
        if (current && current->appState) {
            throw std::runtime_error("An Application instance already exists.");
        }

        if (!current) {
            current             = std::make_shared<RenderContextState>();
            gRenderContextState = current;
        }

        current->appState = std::make_unique<ApplicationState>(args);
        // Once an Application manages the lifetime, drop any module-level
        // headless lease so the Application shuts down as soon as all Python
        // references to it and its resources are released.
        gModuleHeadlessLease.reset();
        state = std::move(current);
    }

    ApplicationWrapper() : ApplicationWrapper({"vclib_app"}) {}

    int exec()
    {
        pybind11::gil_scoped_release release;
        return state->appState->app->exec();
    }
};

void initApplication(pybind11::module& m)
{
    namespace py = pybind11;

    py::class_<ApplicationWrapper> c(m, "Application");

    c.def(py::init<const std::vector<std::string>&>(), py::arg("args"));
    c.def(py::init<>());

    c.def("exec", &ApplicationWrapper::exec);
}

} // namespace vcl::bind
