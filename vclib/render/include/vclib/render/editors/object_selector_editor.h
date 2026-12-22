// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_RENDER_EDITORS_OBJECT_SELECTOR_EDITOR_H
#define VCL_RENDER_EDITORS_OBJECT_SELECTOR_EDITOR_H

#include "editor.h"

#include <vclib/render/settings/object_selector_editor_settings.h>

namespace vcl {

template<typename ViewerDrawer>
class ObjectSelectorEditor : public Editor<ViewerDrawer>
{
    using Base = Editor<ViewerDrawer>;

    // a callback function called when an object is selected
    std::function<void(uint)> mOnObjectSelectedFunction = nullptr;

    ObjectSelectorEditorSettings mSettings;

public:
    using MouseMap = ObjectSelectorEditorSettings::MouseMap;

    void setOnObjectSelectedFunction(const std::function<void(uint)>& f)
    {
        mOnObjectSelectedFunction = f;
    }

    MouseMap& mouseBindings() { return mSettings.mouseBindings; }

    const MouseMap& mouseBindings() const { return mSettings.mouseBindings; }

    // Editor implementation

    void onViewerSet() override
    {
        Base::viewerRegisterGlobalAction(
            "Toggle Object Selector",
            {Key::M, {KeyModifier::NO_MODIFIER}},
            [this]() {
                Base::setActive(!Base::isActive());
                Base::viewerUpdate();
            });
    }

    std::string name() const override { return "Object Selector"; }

    EditorSettings& settings() override { return mSettings; }

    const EditorSettings& settings() const override { return mSettings; }

    void draw(uint viewId) override {}

    bool onMousePress(
        vcl::MouseButton::Enum   button,
        double                   x,
        double                   y,
        const vcl::KeyModifiers& modifiers) override
    {
        return performClick(button, x, y, modifiers, false);
    }

    bool onMouseDoubleClick(
        vcl::MouseButton::Enum   button,
        double                   x,
        double                   y,
        const vcl::KeyModifiers& modifiers) override
    {
        return performClick(button, x, y, modifiers, true);
    }

private:
    bool performClick(
        vcl::MouseButton::Enum   button,
        double                   x,
        double                   y,
        const vcl::KeyModifiers& modifiers,
        bool                     doubleClick)
    {
        const bool block =
            doubleClick ? Base::onMouseDoubleClick(button, x, y, modifiers) :
                          Base::onMousePress(button, x, y, modifiers);

        if (block)
            return true;

        auto action =
            mSettings.mouseBindings.action({button, modifiers, doubleClick});
        if (action.has_value() &&
            action.value() == ObjectSelectorAction::SELECT_OBJECT) {
            auto callback =
                [this](ushort id, ushort /*customId*/, uint /*elementId*/) {
                    if (id == vcl::USHORT_NULL)
                        return;

                    if (mOnObjectSelectedFunction)
                        mOnObjectSelectedFunction(id);
                    else
                        Base::drawList()->setSelectedObjectId(id);
                };

            Base::viewerReadElementIdRequest(x, y, callback);
            return true; // Smart blocking: consumed event
        }

        return false;
    }
};

} // namespace vcl

#endif // VCL_RENDER_EDITORS_OBJECT_SELECTOR_EDITOR_H
