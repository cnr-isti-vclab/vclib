// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_RENDER_DRAWERS_ABSTRACT_VIEWER_DRAWER_H
#define VCL_RENDER_DRAWERS_ABSTRACT_VIEWER_DRAWER_H

#include "trackball_event_drawer.h"

#include <vclib/render/drawable/drawable_axis.h>
#include <vclib/render/drawable/drawable_object_vector.h>
#include <vclib/render/drawers/event_drawer.h>
#include <vclib/render/editors.h>
#include <vclib/render/input/action_map_group.h>
#include <vclib/render/read_buffer_types.h>
#include <vclib/render/settings/viewer_settings.h>

#include <vclib/space/core.h>

#include <nlohmann/json.hpp>

#include <memory>
#include <ranges>

namespace vcl {

/**
 * @brief The AbstractViewerDrawer class is a base class for all viewer drawers
 * implementations.
 *
 * It provides all the common functionalities of a viewer, but not the core
 * rendering functionalities. It is meant to be subclassed by a concrete viewer
 * drawer implementation.
 */
template<typename DerivedRenderApp>
class AbstractViewerDrawer : public TrackBallEventDrawer<DerivedRenderApp>
{
public:
    using GlobalActionCallback = std::function<void()>;
    using GlobalActionMap      = ViewerSettings::ViewerGlobalActionMap;

private:
    using Base = TrackBallEventDrawer<DerivedRenderApp>;
    using DRA  = DerivedRenderApp;

    bool mReadRequested = false;

    bool                      mEditorsEventsEnabled = true;
    std::function<void(bool)> mOnEditorsEventsEnabledChangedCallback;

    std::map<std::string, GlobalActionCallback> mGlobalActionRegistry;

    DrawableAxis mDrawAxis;

    std::function<void(void)> mCustomShortcutToggleAxisCallback = [this]() {
        toggleAxisVisibility();
    };

protected:
    /// @brief Manages the history of undoable actions performed in the viewer.
    UndoRedoStack mUndoRedoStack;

    ViewerSettings mViewerSettings;

    // the list of drawable objects
    // it could be owned by the viewer, or it could be shared with other
    // objects (e.g. the window that contains the viewer along with other
    // widgets)
    std::shared_ptr<DrawableObjectVector> mDrawList =
        std::make_shared<DrawableObjectVector>();

    std::vector<std::shared_ptr<Editor<AbstractViewerDrawer>>> mEditors;

public:
    using EditorType = Editor<AbstractViewerDrawer>;
    using ViewerType = AbstractViewerDrawer;

    TrackballSettings& trackballSettings() override { return mViewerSettings; }

    const TrackballSettings& trackballSettings() const override
    {
        return mViewerSettings;
    }

    AbstractViewerDrawer(uint width = 1024, uint height = 768) :
            Base(width, height)
    {
        registerGlobalActions();
    }

    ~AbstractViewerDrawer() = default;

    bool isEditorsEventsEnabled() const { return mEditorsEventsEnabled; }

    void setEditorsEventsEnabled(bool enabled)
    {
        if (mEditorsEventsEnabled != enabled) {
            mEditorsEventsEnabled = enabled;
            if (mOnEditorsEventsEnabledChangedCallback) {
                mOnEditorsEventsEnabledChangedCallback(mEditorsEventsEnabled);
            }
            requestUpdate();
        }
    }

    void toggleEditorsEventsEnabled()
    {
        setEditorsEventsEnabled(!mEditorsEventsEnabled);
    }

    /**
     * @brief Pushes a new action onto the undo/redo stack.
     * @param[in] action: The action to push.
     */
    void pushUndoRedoAction(std::unique_ptr<UndoRedoAction> action)
    {
        mUndoRedoStack.pushAction(std::move(action));
    }

    /**
     * @brief Undoes the last action in the undo/redo stack, if any.
     * Triggers a viewer update if an action was undone.
     */
    void undo()
    {
        if (mUndoRedoStack.undo())
            requestUpdate();
    }

    /**
     * @brief Redoes the last undone action in the undo/redo stack, if any.
     * Triggers a viewer update if an action was redone.
     */
    void redo()
    {
        if (mUndoRedoStack.redo())
            requestUpdate();
    }

    void setOnEditorsEventsEnabledChangedCallback(
        std::function<void(bool)> callback)
    {
        mOnEditorsEventsEnabledChangedCallback = std::move(callback);
    }

    /**
     * @brief Registers a global action and its default shortcut.
     *
     * @param[in] name: The unique name of the global action.
     * @param[in] defaultShortcut: The default keyboard shortcut.
     * @param[in] callback: The callback to execute when the action is
     * triggered.
     */
    void registerGlobalAction(
        const std::string&                                     name,
        const std::vector<std::pair<Key::Enum, KeyModifiers>>& defaultShortcuts,
        GlobalActionCallback                                   callback)
    {
        mGlobalActionRegistry[name] = std::move(callback);
        mViewerSettings.globalActionMap.registerActions({
            {name, name, defaultShortcuts}
        });
    }

    void registerGlobalAction(
        const std::string&                 name,
        std::pair<Key::Enum, KeyModifiers> defaultShortcut,
        GlobalActionCallback               callback)
    {
        registerGlobalAction(
            name,
            std::vector<std::pair<Key::Enum, KeyModifiers>> {defaultShortcut},
            std::move(callback));
    }

    const DrawableObjectVector& drawableObjectVector() const
    {
        return *mDrawList;
    }

    DrawableObjectVector& drawableObjectVector() { return *mDrawList; }

    void setDrawableObjectVector(const std::shared_ptr<DrawableObjectVector>& v)
    {
        mDrawList = v;

        for (auto obj : *mDrawList) {
            obj->init();
        }

        for (std::shared_ptr<EditorType>& editor : mEditors) {
            if (editor) {
                editor->setDrawableObjectVector(mDrawList);
            }
        }

        fitScene();
    }

    const ViewerSettings& viewerSettings() const { return mViewerSettings; }

    std::vector<ActionMapGroup> actionMapGroups()
    {
        std::vector<ActionMapGroup> groups;

        auto viewerMaps = mViewerSettings.actionMaps();
        if (!viewerMaps.empty()) {
            groups.push_back({"Viewer", std::move(viewerMaps)});
        }

        for (auto& editor : mEditors) {
            auto editorMaps = editor->settings().actionMaps();
            if (!editorMaps.empty()) {
                groups.push_back({editor->name(), std::move(editorMaps)});
            }
        }

        return groups;
    }

    void setViewerSettings(const ViewerSettings& settings)
    {
        mViewerSettings = settings;
        DRA::DRW::setCanvasDefaultClearColor(
            derived(), settings.backgroundColor);
    }

    void loadSettings(const nlohmann::json& j)
    {
        if (j.contains("Viewer")) {
            ViewerSettings settings = mViewerSettings;
            settings.loadSettings(j["Viewer"]);
            derived()->setViewerSettings(settings);
        }
        if (j.contains("Editors")) {
            for (auto& editor : mEditors) {
                if (editor)
                    editor->loadSettings(j["Editors"]);
            }
        }
    }

    void saveSettings(nlohmann::json& j) const
    {
        // must be nested under "Viewer" to mirror loadSettings()
        mViewerSettings.saveSettings(j["Viewer"]);
        for (const auto& editor : mEditors) {
            if (editor)
                editor->saveSettings(j["Editors"]);
        }
    }

    /**
     * @brief Pushes a new editor of the specified type into the viewer's editor
     * list.
     *
     * The editor is instantiated and initialized with the viewer and drawable
     * list.
     *
     * @tparam ET The template type of the Editor to push.
     * @param[in] active Whether the editor should be active upon creation.
     * @return A shared pointer to the newly created editor.
     */
    template<template<typename> typename ET>
    auto pushEditor(bool active = false, const nlohmann::json& j = {})
    {
        auto editor = std::make_shared<ET<ViewerType>>();
        mEditors.push_back(editor);
        editor->setViewer(this);
        editor->onViewerSet();
        editor->setDrawableObjectVector(mDrawList);
        editor->setActive(active);

        if (j.contains("Editors")) {
            editor->loadSettings(j["Editors"]);
            editor->refreshSettings();
        }

        return editor;
    }

    void refreshEditors()
    {
        for (std::shared_ptr<EditorType>& editor : mEditors) {
            editor->refresh();
        }
    }

    /**
     * @brief Helper function to add a DrawableObject to the scene.
     *
     * In addition to pushing the object to the underlying vector, this helper
     * safely calls `init()` on the newly added object (required to initialize
     * OpenGL/BGFX buffers) and calls `refreshEditors()` to update any GUI
     * components.
     *
     * If you choose to manually manipulate the vector via
     * `drawableObjectVector()`, you are responsible for calling `init()` on new
     * elements and `refreshEditors()`.
     */
    template<typename U>
    requires std::derived_from<std::remove_cvref_t<U>, DrawableObject> &&
             (!std::is_abstract_v<std::remove_cvref_t<U>>)
    uint pushDrawableObject(U&& obj)
    {
        mDrawList->pushBack(std::forward<U>(obj));
        mDrawList->back()->init();
        refreshEditors();
        return mDrawList->size() - 1;
    }

    /**
     * @brief Helper function to add a shared_ptr of DrawableObject to the
     * scene.
     *
     * In addition to pushing the object to the underlying vector, this helper
     * safely calls `init()` on the newly added object (required to initialize
     * OpenGL/BGFX buffers) and calls `refreshEditors()` to update any GUI
     * components.
     */
    uint pushDrawableObject(std::shared_ptr<DrawableObject> obj)
    {
        mDrawList->pushBack(std::move(obj));
        mDrawList->back()->init();
        refreshEditors();
        return mDrawList->size() - 1;
    }

    /**
     * @brief Helper function to add a collection/range of DrawableObjects to
     * the scene in batch.
     *
     * In addition to pushing the objects to the underlying vector, this helper
     * safely calls `init()` on each newly added object (required to initialize
     * OpenGL/BGFX buffers) and calls `refreshEditors()` once at the end to
     * update any GUI components, avoiding redundant editor refreshes.
     *
     * @tparam R A range type satisfying std::ranges::input_range.
     * @param[in] objs: The range of objects to add (either concrete
     * DrawableObjects or std::shared_ptr<DrawableObject>).
     * @return The starting index of the newly added objects in the draw list.
     */
    template<typename R>
    requires std::ranges::input_range<R>
    uint pushDrawableObjects(R&& objs)
    {
        uint startIdx = mDrawList->size();
        for (auto&& obj : objs) {
            using ElementType = std::remove_cvref_t<decltype(obj)>;
            constexpr bool canMove =
                std::is_rvalue_reference_v<decltype(obj)> ||
                std::is_rvalue_reference_v<R&&>;

            if constexpr (std::is_convertible_v<
                              ElementType,
                              std::shared_ptr<DrawableObject>>) {
                if constexpr (canMove) {
                    mDrawList->pushBack(std::move(obj));
                }
                else {
                    mDrawList->pushBack(obj);
                }
            }
            else {
                static_assert(
                    std::derived_from<ElementType, DrawableObject> &&
                        (!std::is_abstract_v<ElementType>),
                    "Objects must derive from DrawableObject and not be "
                    "abstract.");
                if constexpr (canMove) {
                    mDrawList->pushBack(std::move(obj));
                }
                else {
                    mDrawList->pushBack(obj);
                }
            }
            mDrawList->back()->init();
        }
        if (mDrawList->size() > startIdx) {
            refreshEditors();
        }
        return startIdx;
    }

    bool removeDrawableObject(uint id)
    {
        if (id >= mDrawList->size())
            return false;
        mDrawList->erase(id);
        refreshEditors();
        requestUpdate();
        return true;
    }

    /**
     * @brief Helper function to insert a DrawableObject at a specific position.
     *
     * Safely calls `init()` on the newly added object and calls
     * `refreshEditors()`.
     */
    template<typename U>
    requires std::derived_from<std::remove_cvref_t<U>, DrawableObject> &&
             (!std::is_abstract_v<std::remove_cvref_t<U>>)
    bool insertDrawableObject(uint pos, U&& obj)
    {
        if (pos > mDrawList->size())
            return false;
        mDrawList->insert(pos, std::forward<U>(obj));
        mDrawList->at(pos)->init();
        refreshEditors();
        return true;
    }

    /**
     * @brief Helper function to insert a shared_ptr of DrawableObject at a
     * specific position.
     *
     * Safely calls `init()` on the newly added object and calls
     * `refreshEditors()`.
     */
    bool insertDrawableObject(uint pos, std::shared_ptr<DrawableObject> obj)
    {
        if (pos > mDrawList->size())
            return false;
        mDrawList->insert(pos, std::move(obj));
        mDrawList->at(pos)->init();
        refreshEditors();
        return true;
    }

    /**
     * @brief Helper function to clear all objects from the scene.
     *
     * Clears the underlying vector and safely calls `refreshEditors()`.
     */
    void clearDrawableObjects()
    {
        mDrawList->clear();
        refreshEditors();
        requestUpdate();
    }

    /**
     * @brief Checks if the axis indicator is currently visible.
     *
     * @return true if the axis indicator is visible, false otherwise.
     */
    bool isAxisVisible() const { return mDrawAxis.isVisible(); }

    /**
     * @brief Toggles the visibility of the axis indicator.
     *
     * Flips the visibility state of the axis and requests a viewer update.
     */
    void toggleAxisVisibility()
    {
        mDrawAxis.setVisibility(!mDrawAxis.isVisible());
        requestUpdate();
    }

    /**
     * @brief Sets a custom callback for the axis visibility shortcut.
     *
     * By default, pressing 'A' toggles the axis visibility. This method allows
     * replacing the default behaviour with custom logic (e.g. triggering UI
     * buttons).
     *
     * @param[in] callback A callable invoked when the shortcut key is pressed.
     */
    void setShortcutToggleAxisCallback(std::function<void(void)> callback)
    {
        mCustomShortcutToggleAxisCallback = callback;
    }

    void fitScene()
    {
        Point3f sceneCenter;
        float   sceneRadius = 1;

        Box3d bb = mDrawList->boundingBox();

        if (!bb.isNull()) {
            sceneCenter = bb.center().cast<float>();
            sceneRadius = bb.diagonal();
        }

        Base::fitScene(sceneCenter, sceneRadius);
    }

    void fitView()
    {
        Point3f sceneCenter = mDrawList->center().cast<float>();

        Base::fitView(sceneCenter);
    }

    /**
     * @brief Retrieves the current background color.
     * @return The current background color.
     */
    const Color& backgroundColor() const
    {
        return mViewerSettings.backgroundColor;
    }

    /**
     * @brief Sets the background color.
     * @param[in] color: The new background color.
     */
    void setBackgroundColor(const Color& color)
    {
        mViewerSettings.backgroundColor = color;
        DRA::DRW::setCanvasDefaultClearColor(derived(), color);
    }

    void onInit(uint) override
    {
        DRA::DRW::setCanvasDefaultClearColor(
            derived(), mViewerSettings.backgroundColor);
        mDrawList->init();
    }

    void onClose() override
    {
        // drop the editors and our reference to the drawable objects, so that
        // their resources are released (if they are not shared elsewhere)
        mEditors.clear();
        mDrawList = std::make_shared<DrawableObjectVector>();
    }

    void onDrawContent(uint viewId) override
    {
        Base::onDrawContent(viewId);

        for (const auto& editor : mEditors) {
            if (editor->isActive())
                editor->drawContent(viewId);
        }
    }

    void onDraw(uint viewId) override
    {
        Base::onDraw(viewId);

        if (mDrawAxis.isVisible()) {
            DrawObjectSettings settings;
#ifdef VCLIB_RENDER_BACKEND_BGFX
            settings.viewId = viewId;
#endif // VCLIB_RENDER_BACKEND_BGFX
            mDrawAxis.draw(settings);
        }

        for (const auto& editor : mEditors) {
            if (editor->isActive())
                editor->draw(viewId);
        }
    }

    bool onKeyPress(Key::Enum key, const KeyModifiers& modifiers) override
    {
        bool block = false;

        // global actions (e.g. Escape to toggle editor events) always fire,
        // even when editor events are disabled, otherwise they could never
        // be used to re-enable them
        auto actionNameOpt =
            mViewerSettings.globalActionMap.action({key, modifiers});
        if (actionNameOpt.has_value()) {
            auto it = mGlobalActionRegistry.find(actionNameOpt.value());
            if (it != mGlobalActionRegistry.end()) {
                it->second();
                return true;
            }
        }

        if (mEditorsEventsEnabled) {
            for (const auto& editor : mEditors) {
                if (!block && editor->isActive())
                    block = editor->onKeyPress(key, modifiers);
            }
        }

        if (!block)
            block = Base::onKeyPress(key, modifiers);

        return block;
    }

    bool onKeyRelease(Key::Enum key, const KeyModifiers& modifiers) override
    {
        bool block = false;

        if (mEditorsEventsEnabled) {
            for (const auto& editor : mEditors) {
                if (!block && editor->isActive())
                    block = editor->onKeyRelease(key, modifiers);
            }
        }

        if (!block)
            block = Base::onKeyRelease(key, modifiers);

        return block;
    }

    bool onMouseMove(double x, double y, const KeyModifiers& modifiers) override
    {
        bool block = false;

        if (mEditorsEventsEnabled) {
            for (const auto& editor : mEditors) {
                if (!block && editor->isActive())
                    block = editor->onMouseMove(x, y, modifiers);
            }
        }

        if (!block)
            block = Base::onMouseMove(x, y, modifiers);

        return block;
    }

    bool onMousePress(
        vcl::MouseButton::Enum   button,
        double                   x,
        double                   y,
        const vcl::KeyModifiers& modifiers) override
    {
        bool block = false;

        if (mEditorsEventsEnabled) {
            for (const auto& editor : mEditors) {
                if (!block && editor->isActive())
                    block = editor->onMousePress(button, x, y, modifiers);
            }
        }

        if (!block) {
            auto actionOpt =
                Base::mouseAtomicMap().action({button, modifiers, false});
            if (actionOpt.has_value() &&
                actionOpt.value() == TrackballMotionType::FOCUS) {
                derived()->readDepthRequest(x, y, true);
                block = true;
            }
        }

        if (!block)
            block = Base::onMousePress(button, x, y, modifiers);

        return block;
    }

    bool onMouseRelease(
        MouseButton::Enum   button,
        double              x,
        double              y,
        const KeyModifiers& modifiers) override
    {
        bool block = false;

        if (mEditorsEventsEnabled) {
            for (const auto& editor : mEditors) {
                if (!block && editor->isActive())
                    block = editor->onMouseRelease(button, x, y, modifiers);
            }
        }

        if (!block)
            block = Base::onMouseRelease(button, x, y, modifiers);

        return block;
    }

    bool onMouseDoubleClick(
        MouseButton::Enum   button,
        double              x,
        double              y,
        const KeyModifiers& modifiers) override
    {
        bool block = false;

        if (mEditorsEventsEnabled) {
            for (const auto& editor : mEditors) {
                if (!block && editor->isActive())
                    block = editor->onMouseDoubleClick(button, x, y, modifiers);
            }
        }

        if (!block)
            block = Base::onMouseDoubleClick(button, x, y, modifiers);

        if (!block) {
            auto actionOpt =
                Base::mouseAtomicMap().action({button, modifiers, true});
            if (actionOpt.has_value() &&
                actionOpt.value() == TrackballMotionType::FOCUS) {
                derived()->readDepthRequest(x, y, true);
                block = true;
            }
        }

        return block;
    }

    bool onMouseScroll(double x, double y, const KeyModifiers& modifiers)
        override
    {
        bool block = false;

        if (mEditorsEventsEnabled) {
            for (const auto& editor : mEditors) {
                if (!block && editor->isActive())
                    block = editor->onMouseScroll(x, y, modifiers);
            }
        }

        if (!block)
            block = Base::onMouseScroll(x, y, modifiers);

        return block;
    }

    uint canvasViewId() const { return DRA::DRW::canvasViewId(derived()); }

    auto canvasFrameBuffer() const
    {
        return DRA::DRW::canvasFrameBuffer(derived());
    }

    auto canvasSize() const { return DRA::DRW::canvasSize(derived()); }

    auto dpiScale() const { return DRA::DRW::dpiScale(derived()); }

    void readDepthRequest(double x, double y, bool homogeneousNDC = true)
    {
        using ReadData   = ReadBufferTypes::ReadData;
        using FloatData  = ReadBufferTypes::FloatData;
        using MatrixType = Base::MatrixType;

        if (mReadRequested)
            return;

        // get point
        const Point2d p(x, y);

        // create the callback
        const auto proj = Base::projectionMatrix();
        const auto view = Base::viewMatrix();
        // viewport
        auto size = DRA::DRW::canvasSize(derived());

        const Point4f vp = {.0f, .0f, float(size.x()), float(size.y())};

        auto callback = [=, this](const ReadData& dt) {
            const auto& data = std::get<FloatData>(dt);
            assert(data.size() == 1);
            const float depth = data[0];

            mReadRequested = false;

            // if the depth is 1.0, the point is not in the scene
            if (depth == 1.0f) {
                return;
            }

            // unproject the point (p is in window coordinates, top-left origin)
            const Point3f winPos(p.x(), p.y(), depth);
            auto          unproj = unprojectWindowPosition(
                winPos, MatrixType(proj * view), vp, homogeneousNDC);

            this->focus(unproj);
            derived()->update();
        };

        mReadRequested =
            DRA::DRW::readDepth(derived(), Point2i(p.x(), p.y()), callback);
        if (mReadRequested)
            derived()->update();
    }

    /**
     * @brief Requests the canvas to read the Object ID, Custom ID, and Element
     * ID at the given window coordinates.
     *
     * @param[in] x: The x coordinate of the point, in window pixels.
     * @param[in] y: The y coordinate of the point, in window pixels.
     * @param[in] idCallback: Callback invoked asynchronously with
     * `(objectId, customId, elementId)`, where `objectId` is unpacked from the
     * lower 16 bits and `customId` from the upper 16 bits of the first 32-bit
     * ID target, and `elementId` from the second 32-bit target.
     * @param[in] radius: Pixel neighborhood radius around `(x, y)` to search
     * for the closest valid hit.
     */
    void readElementIdRequest(
        double                                    x,
        double                                    y,
        std::function<void(ushort, ushort, uint)> idCallback,
        uint                                      radius = 0)
    {
        using ReadData = ReadBufferTypes::ReadData;

        if (mReadRequested)
            return;

        // get point
        const Point2i p(static_cast<int>(x), static_cast<int>(y));

        const auto canvasSize = DRA::DRW::canvasSize(derived());

        // Compute the exact clamped window dimensions matching
        // ReadFromGPUBuffer
        const int startX = std::max(0, p.x() - static_cast<int>(radius));
        const int endX   = std::min(
            static_cast<int>(canvasSize.x()) - 1,
            p.x() + static_cast<int>(radius));
        const int startY = std::max(0, p.y() - static_cast<int>(radius));
        const int endY   = std::min(
            static_cast<int>(canvasSize.y()) - 1,
            p.y() + static_cast<int>(radius));

        const int winWidth  = endX - startX + 1;
        const int winHeight = endY - startY + 1;

        // Exact position of the click relative to the window origin (startX,
        // startY)
        const int clickX = p.x() - startX;
        const int clickY = p.y() - startY;

        auto callback = [=, this](const ReadData& dt) {
            const auto& data = std::get<ReadBufferTypes::ByteData>(dt);

            assert(data.size() % 8 == 0 && "Corrupted ID buffer size");
            assert(
                data.size() == static_cast<size_t>(winWidth * winHeight * 8) &&
                "Buffer size mismatch");

            ushort bestObjectId  = vcl::USHORT_NULL;
            ushort bestCustomId  = vcl::USHORT_NULL;
            uint   bestElementId = 0;
            double min_dist      = 1e9;

            size_t count = data.size() / 8;
            for (size_t i = 0; i < count; ++i) {
                const uint id_with_custom =
                    *reinterpret_cast<const uint32_t*>(&data[i * 8]);
                const uint elementId =
                    *reinterpret_cast<const uint32_t*>(&data[i * 8 + 4]);

                if (id_with_custom != vcl::UINT_NULL) {
                    int    px   = i % winWidth;
                    int    py   = i / winWidth;
                    double dist = (px - clickX) * (px - clickX) +
                                  (py - clickY) * (py - clickY);
                    if (dist < min_dist) {
                        min_dist = dist;
                        bestObjectId =
                            static_cast<ushort>(id_with_custom & 0xFFFF);
                        bestCustomId =
                            static_cast<ushort>(id_with_custom >> 16);
                        bestElementId = elementId;
                    }
                }
            }

            mReadRequested = false;

            idCallback(bestObjectId, bestCustomId, bestElementId);
            derived()->update();
        };

        mReadRequested = DRA::DRW::readId(derived(), p, callback, radius);
        if (mReadRequested)
            derived()->update();
    }

    void requestUpdate() { derived()->update(); }

    void setContinuousRedraw(bool enabled)
    {
        DRA::DRW::setContinuousRedraw(derived(), enabled);
    }

private:
    void registerGlobalActions()
    {
        registerGlobalAction(
            "Toggle Editors Events",
            {Key::ESCAPE, {KeyModifier::NO_MODIFIER}},
            [this]() { toggleEditorsEventsEnabled(); });

        registerGlobalAction(
            "Fit Scene", {Key::R, {KeyModifier::NO_MODIFIER}}, [this]() {
                fitScene();
            });

        registerGlobalAction(
            "Toggle Axis", {Key::A, {KeyModifier::NO_MODIFIER}}, [this]() {
                if (mCustomShortcutToggleAxisCallback)
                    mCustomShortcutToggleAxisCallback();
            });

        registerGlobalAction(
            "Take Screenshot", {Key::S, {KeyModifier::CONTROL}}, [this]() {
                DRA::DRW::screenshot(derived(), "viewer_screenshot.png");
            });

        registerGlobalAction(
            "Undo", {Key::Z, {KeyModifier::CONTROL}}, [this]() { undo(); });

        registerGlobalAction(
            "Redo",
            {
                {Key::Y, {KeyModifier::CONTROL}                    },
                {Key::Z, {KeyModifier::CONTROL, KeyModifier::SHIFT}}
        },
            [this]() { redo(); });

        registerGlobalAction(
            "Toggle Trackball", {Key::T, {KeyModifier::NO_MODIFIER}}, [this]() {
                if (this->mCustomShortcutToggleTrackballCallback)
                    this->mCustomShortcutToggleTrackballCallback();
            });
    }

    auto* derived() { return static_cast<DRA*>(this); }

    const auto* derived() const { return static_cast<const DRA*>(this); }
};

} // namespace vcl

#endif // VCL_RENDER_DRAWERS_ABSTRACT_VIEWER_DRAWER_H
