// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bindings/core/base/logger/abstract_logger.h>

#include <vclib/base.h>

namespace vcl::bind {

void initAbstractLogger(pybind11::module& m)
{
    namespace py = pybind11;

    py::class_<AbstractLogger> c(m, "AbstractLogger");

    // define LogLevel enum
    py::enum_<AbstractLogger::LogLevel> llEnum(c, "LogLevel");
    llEnum.value("ERROR_LOG", AbstractLogger::ERROR_LOG);
    llEnum.value("WARNING_LOG", AbstractLogger::WARNING_LOG);
    llEnum.value("MESSAGE_LOG", AbstractLogger::MESSAGE_LOG);
    llEnum.value("PROGRESS_LOG", AbstractLogger::PROGRESS_LOG);
    llEnum.value("DEBUG_LOG", AbstractLogger::DEBUG_LOG);
    llEnum.export_values();

    py::enum_<AbstractLogger::ProgressMode> pmEnum(c, "ProgressMode");
    pmEnum.value("TIME", AbstractLogger::ProgressMode::TIME);
    pmEnum.value("PERCENTAGE", AbstractLogger::ProgressMode::PERCENTAGE);
    pmEnum.export_values();

    c.def("enable_indentation", &AbstractLogger::enableIndentation);
    c.def("disable_indentation", &AbstractLogger::disableIndentation);
    c.def("enable_print_percentage", &AbstractLogger::enablePrintPercentage);
    c.def("disable_print_percentage", &AbstractLogger::disablePrintPercentage);
    c.def("set_print_level", &AbstractLogger::setPrintLevel, py::arg("level"));
    c.def(
        "enable_print_message_during_progress",
        &AbstractLogger::enablePrintMessageDuringProgress);
    c.def(
        "disable_print_message_during_progress",
        &AbstractLogger::disablePrintMessageDuringProgress);
    c.def("enable_print_timer", &AbstractLogger::enablePrintTimer);
    c.def("disable_print_timer", &AbstractLogger::disablePrintTimer);
    c.def(
        "set_max_line_width",
        &AbstractLogger::setMaxLineWidth,
        py::arg("width"));

    c.def("reset", &AbstractLogger::reset);
    c.def("start_timer", &AbstractLogger::startTimer);
    c.def("stop_timer", &AbstractLogger::stopTimer);
    c.def("time", &AbstractLogger::time);

    c.def(
        "start_new_task",
        &AbstractLogger::startNewTask,
        py::arg("from_perc"),
        py::arg("to_perc"),
        py::arg("action"));
    c.def("end_task", &AbstractLogger::endTask, py::arg("action"));

    c.def("percentage", &AbstractLogger::percentage);
    c.def("set_percentage", &AbstractLogger::setPercentage, py::arg("perc"));

    c.def(
        "log",
        [](const AbstractLogger& self, const std::string& msg) {
            self.log(msg);
        },
        py::arg("msg"));
    c.def(
        "log",
        [](const AbstractLogger&    self,
           AbstractLogger::LogLevel lvl,
           const std::string&       msg) { self.log(lvl, msg); },
        py::arg("lvl"),
        py::arg("msg"));
    c.def(
        "log",
        [](AbstractLogger& self, uint perc, const std::string& msg) {
            self.log(perc, msg);
        },
        py::arg("perc"),
        py::arg("msg"));
    c.def(
        "log",
        [](AbstractLogger&          self,
           uint                     perc,
           AbstractLogger::LogLevel lvl,
           const std::string&       msg) { self.log(perc, lvl, msg); },
        py::arg("perc"),
        py::arg("lvl"),
        py::arg("msg"));

    c.def(
        "start_progress",
        &AbstractLogger::startProgress,
        py::arg("msg"),
        py::arg("progress_size"),
        py::arg("mode")           = AbstractLogger::ProgressMode::TIME,
        py::arg("print_interval") = 1.0,
        py::arg("start_perc")     = 0,
        py::arg("end_perc")       = 100);
    c.def("end_progress", &AbstractLogger::endProgress);
    c.def("progress", &AbstractLogger::progress, py::arg("n"));
}

} // namespace vcl::bind
