// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_RENDER_SETTINGS_OBJECT_SELECTOR_EDITOR_SETTINGS_H
#define VCL_RENDER_SETTINGS_OBJECT_SELECTOR_EDITOR_SETTINGS_H

#include <vclib/render/input/input.h>
#include <vclib/render/input/input_action_map.h>
#include <vclib/render/settings/editor_settings.h>

#include <nlohmann/json.hpp>

#include <stdexcept>

namespace vcl {

enum class ObjectSelectorAction { SELECT_OBJECT };

inline std::string toString(ObjectSelectorAction action)
{
    switch (action) {
    case ObjectSelectorAction::SELECT_OBJECT: return "Select Object";
    default: return "Unknown";
    }
}

inline void fromString(const std::string& str, ObjectSelectorAction& out)
{
    if (str == "Select Object")
        out = ObjectSelectorAction::SELECT_OBJECT;
    else
        throw std::invalid_argument(
            "Invalid ObjectSelectorAction string: " + str);
}

struct ObjectSelectorEditorSettings : public EditorSettings
{
    using MouseMap = InputActionMap<MouseInput, ObjectSelectorAction>;

    /**
     * @brief The mouse input action map for this editor.
     */
    MouseMap mouseBindings = defaultMouseMap();

    /**
     * @brief Resets the settings and bindings to their default values.
     */
    void resetDefaults() { mouseBindings.resetToDefaults(); }

    /**
     * @brief Retrieves the action maps associated with this editor.
     */
    std::vector<std::reference_wrapper<AbstractInputActionMap>> actionMaps()
        override
    {
        return {mouseBindings};
    }

    /**
     * @brief Retrieves the action maps associated with this editor.
     */
    std::vector<std::reference_wrapper<const AbstractInputActionMap>>
    actionMaps() const override
    {
        return {mouseBindings};
    }

    /**
     * @brief Loads the settings from a JSON object.
     * @param[in] j: the JSON object to read from.
     */
    void loadSettings(const nlohmann::json& j) override
    {
        EditorSettings::loadSettings(j);
    }

private:
    static MouseMap defaultMouseMap()
    {
        using enum MouseButton::Enum;
        using enum KeyModifier::Enum;
        MouseMap map("Object Selector Mouse Actions");
        map.registerActions({
            {ObjectSelectorAction::SELECT_OBJECT,
             "Select Object", {MouseInput {RIGHT, {NO_MODIFIER}, false}}}
        });
        return map;
    }
};

} // namespace vcl

#endif // VCL_RENDER_SETTINGS_OBJECT_SELECTOR_EDITOR_SETTINGS_H
