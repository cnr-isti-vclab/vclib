// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bindings/render/application.h>
#include <vclib/render/application.h>

#include <pybind11/stl.h>

#include <stdexcept>
#include <string>
#include <vector>

namespace vcl::bind {

struct ApplicationState
{
    int                      argc;
    std::vector<std::string> args_str;
    std::vector<char*>       argv;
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

namespace {

std::weak_ptr<ApplicationState> applicationState;

} // namespace

std::shared_ptr<ApplicationState> currentApplicationState()
{
    return applicationState.lock();
}

// ApplicationWrapper is needed to manage the lifetime of argc, args_str, and
// argv. QApplication (used under the hood by vcl::Application) expects argc to
// be passed by reference and both argc and argv must remain valid for the
// entire application duration.
struct ApplicationWrapper
{
    std::shared_ptr<ApplicationState> state;

    explicit ApplicationWrapper(const std::vector<std::string>& args)
    {
        if (currentApplicationState()) {
            throw std::runtime_error(
                "An Application instance already exists.");
        }

        state            = std::make_shared<ApplicationState>(args);
        applicationState = state;
    }

    ApplicationWrapper() : ApplicationWrapper({"vclib_app"})
    {
    }

    int exec()
    {
        pybind11::gil_scoped_release release;
        return state->app->exec();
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
