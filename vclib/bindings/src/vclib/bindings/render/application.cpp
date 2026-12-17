// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bindings/render/application.h>
#include <vclib/render/application.h>

#include <pybind11/stl.h>

#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace vcl::bind {

struct ApplicationState
{
    int                               argc;
    std::vector<std::string>          args_str;
    std::vector<char*>                argv;
    std::unique_ptr<vcl::Application> app;

    explicit ApplicationState(const std::vector<std::string>& args) :
            args_str(args)
    {
        argc = args_str.size();
        for (auto& arg : args_str) {
            argv.push_back(arg.data());
        }
        argv.push_back(nullptr);

        app = std::make_unique<vcl::Application>(argc, argv.data());
    }
};

namespace {

std::weak_ptr<ApplicationState> gApplicationState;

} // namespace

std::shared_ptr<ApplicationState> currentApplicationState()
{
    return gApplicationState.lock();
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
            throw std::runtime_error("An Application instance already exists.");
        }

        state             = std::make_shared<ApplicationState>(args);
        gApplicationState = state;
    }

    ApplicationWrapper() : ApplicationWrapper({"vclib_app"}) {}

    int exec()
    {
        pybind11::gil_scoped_release release;
        return state->app->exec();
    }
};

struct HeadlessApplicationWrapper
{
    std::optional<vcl::HeadlessApplication> app;

    explicit HeadlessApplicationWrapper(
        const std::vector<std::string>& /*args*/) : app(std::in_place)
    {
    }

    HeadlessApplicationWrapper() : app(std::in_place) {}

    int exec()
    {
        if (!app) {
            return 0;
        }
        pybind11::gil_scoped_release release;
        return app->exec();
    }

    void shutdown() { app.reset(); }
};

void initApplication(pybind11::module& m)
{
    namespace py = pybind11;

    py::class_<ApplicationWrapper> c(m, "Application");

    c.def(py::init<const std::vector<std::string>&>(), py::arg("args"));
    c.def(py::init<>());

    c.def("exec", &ApplicationWrapper::exec);

    py::class_<HeadlessApplicationWrapper> hc(m, "HeadlessApplication");

    hc.def(py::init<const std::vector<std::string>&>(), py::arg("args"));
    hc.def(py::init<>());

    hc.def("exec", &HeadlessApplicationWrapper::exec);
    hc.def(
        "__enter__",
        [](HeadlessApplicationWrapper& self) -> HeadlessApplicationWrapper& {
            return self;
        },
        py::return_value_policy::reference_internal);
    hc.def(
        "__exit__",
        [](HeadlessApplicationWrapper& self,
           py::object,
           py::object,
           py::object) { self.shutdown(); });
}

} // namespace vcl::bind
