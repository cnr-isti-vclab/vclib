// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bindings/render/input.h>
#include <vclib/render/input/input.h>

namespace vcl::bind {

void initInput(pybind11::module& m)
{
    namespace py = pybind11;

    py::enum_<KeyModifier::Enum>(m, "KeyModifier")
        .value("SHIFT", KeyModifier::SHIFT)
        .value("CONTROL", KeyModifier::CONTROL)
        .value("ALT", KeyModifier::ALT)
        .value("SUPER", KeyModifier::SUPER)
        .value("NO_MODIFIER", KeyModifier::NO_MODIFIER);

    py::enum_<Key::Enum>(m, "Key")
        .value("SPACE", Key::SPACE)
        .value("_0", Key::_0)
        .value("_1", Key::_1)
        .value("_2", Key::_2)
        .value("_3", Key::_3)
        .value("_4", Key::_4)
        .value("_5", Key::_5)
        .value("_6", Key::_6)
        .value("_7", Key::_7)
        .value("_8", Key::_8)
        .value("_9", Key::_9)
        .value("A", Key::A)
        .value("B", Key::B)
        .value("C", Key::C)
        .value("D", Key::D)
        .value("E", Key::E)
        .value("F", Key::F)
        .value("G", Key::G)
        .value("H", Key::H)
        .value("I", Key::I)
        .value("J", Key::J)
        .value("K", Key::K)
        .value("L", Key::L)
        .value("M", Key::M)
        .value("N", Key::N)
        .value("O", Key::O)
        .value("P", Key::P)
        .value("Q", Key::Q)
        .value("R", Key::R)
        .value("S", Key::S)
        .value("T", Key::T)
        .value("U", Key::U)
        .value("V", Key::V)
        .value("W", Key::W)
        .value("X", Key::X)
        .value("Y", Key::Y)
        .value("Z", Key::Z)
        .value("ESCAPE", Key::ESCAPE)
        .value("LEFT", Key::LEFT)
        .value("UP", Key::UP)
        .value("RIGHT", Key::RIGHT)
        .value("DOWN", Key::DOWN)
        .value("SHIFT_KEY", Key::SHIFT_KEY)
        .value("CONTROL_KEY", Key::CONTROL_KEY)
        .value("SUPER_KEY", Key::SUPER_KEY)
        .value("ALT_KEY", Key::ALT_KEY)
        .value("CAPS_LOCK", Key::CAPS_LOCK)
        .value("NUM_LOCK", Key::NUM_LOCK)
        .value("SCROLL_LOCK", Key::SCROLL_LOCK)
        .value("F1", Key::F1)
        .value("F2", Key::F2)
        .value("F3", Key::F3)
        .value("F4", Key::F4)
        .value("F5", Key::F5)
        .value("F6", Key::F6)
        .value("F7", Key::F7)
        .value("F8", Key::F8)
        .value("F9", Key::F9)
        .value("F10", Key::F10)
        .value("F11", Key::F11)
        .value("F12", Key::F12)
        .value("NP_0", Key::NP_0)
        .value("NP_1", Key::NP_1)
        .value("NP_2", Key::NP_2)
        .value("NP_3", Key::NP_3)
        .value("NP_4", Key::NP_4)
        .value("NP_5", Key::NP_5)
        .value("NP_6", Key::NP_6)
        .value("NP_7", Key::NP_7)
        .value("NP_8", Key::NP_8)
        .value("NP_9", Key::NP_9)
        .value("UNKNOWN", Key::UNKNOWN);

    py::enum_<MouseButton::Enum>(m, "MouseButton")
        .value("LEFT", MouseButton::LEFT)
        .value("RIGHT", MouseButton::RIGHT)
        .value("MIDDLE", MouseButton::MIDDLE)
        .value("NO_BUTTON", MouseButton::NO_BUTTON);

    py::enum_<ScrollAxis::Enum>(m, "ScrollAxis")
        .value("HORIZONTAL", ScrollAxis::HORIZONTAL)
        .value("VERTICAL", ScrollAxis::VERTICAL);
}

} // namespace vcl::bind
