// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_MESH_VIEWER_H
#define VCL_IMGUI_MESH_VIEWER_H

#ifdef VCLIB_WITH_GLFW
#include <vclib/glfw/window_manager.h>
#endif

#include <vclib/imgui/gui/editor_frame.h>
#include <vclib/imgui/imgui_drawer.h>
#include <vclib/imgui/mesh_viewer_imgui_drawer.h>
#include <vclib/render/canvas.h>
#include <vclib/render/concepts/drawable_object.h>
#include <vclib/render/drawable/drawable_mesh.h>
#include <vclib/render/drawable/drawable_object_vector.h>
#include <vclib/render/render_app.h>
#include <vclib/render/settings/viewer_settings.h>

#include <ranges>
#include <utility>

namespace vcl::imgui {

/**
 * @brief An ImGui mesh viewer hosted in a GLFW window or a Qt widget.
 *
 * @tparam WindowManagerT The window manager used by the internal RenderApp.
 */
template<template<typename> typename WindowManagerT>
class MeshViewerT
{
    using ViewerApp = vcl::RenderApp<
        WindowManagerT,
        vcl::Canvas,
        vcl::imgui::ImGuiDrawer,
        vcl::imgui::MeshViewerDrawerImgui>;

    ViewerApp mApp;

public:
    using ViewerType = ViewerApp::ViewerType;

    explicit MeshViewerT(const std::string& title = "VCLib Mesh Viewer") :
            mApp(title)
    {
    }

    /**
     * @brief Returns the ID of the currently selected drawable object.
     */
    uint selectedDrawableObject() const
    {
        return mApp.drawableObjectVector().selectedObjectId();
    }

    /**
     * @brief Returns a shared pointer to the i-th drawable object.
     * @param i The index of the object.
     */
    std::shared_ptr<vcl::DrawableObject> drawableObject(uint i)
    {
        return mApp.drawableObjectVector().at(i);
    }

    /**
     * @brief Returns a const shared pointer to the i-th drawable object.
     * @param i The index of the object.
     */
    std::shared_ptr<const vcl::DrawableObject> drawableObject(uint i) const
    {
        return mApp.drawableObjectVector().at(i);
    }

    /**
     * @brief Returns the number of drawable objects currently in the scene.
     */
    uint drawableObjectsCount() const
    {
        return mApp.drawableObjectVector().size();
    }

    /**
     * @brief Returns a const reference to the underlying DrawableObjectVector.
     */
    const vcl::DrawableObjectVector& drawableObjects() const
    {
        return mApp.drawableObjectVector();
    }

    /**
     * @brief Adds a drawable object to the end of the scene.
     * @param obj The drawable object to add.
     * @param applyDefaultRenderSettings Kept for `MeshViewerConcept`
     * compatibility.
     * @return The ID assigned to the new object.
     */
    template<vcl::DrawableObjectConcept ObjType>
    uint pushDrawableObject(
        ObjType&&             obj,
        [[maybe_unused]] bool applyDefaultRenderSettings = true)
    {
        return mApp.pushDrawableObject(std::forward<ObjType>(obj));
    }

    /**
     * @brief Adds a shared_ptr to a drawable object to the end of the scene.
     * @param obj The drawable object to add.
     * @param applyDefaultRenderSettings Kept for `MeshViewerConcept`
     * compatibility.
     * @return The ID assigned to the new object.
     */
    uint pushDrawableObject(
        std::shared_ptr<vcl::DrawableObject> obj,
        [[maybe_unused]] bool                applyDefaultRenderSettings = true)
    {
        return mApp.pushDrawableObject(std::move(obj));
    }

    /**
     * @brief Adds a collection/range of drawable objects to the end of the
     * scene.
     * @param objs The range of objects to add.
     * @param applyDefaultRenderSettings Kept for `MeshViewerConcept`
     * compatibility.
     * @return The starting ID assigned to the new objects.
     */
    template<typename R>
    requires std::ranges::input_range<R>
    uint pushDrawableObjects(
        R&&                   objs,
        [[maybe_unused]] bool applyDefaultRenderSettings = true)
    {
        return mApp.pushDrawableObjects(std::forward<R>(objs));
    }

    /**
     * @brief Removes a drawable object from the scene by its ID.
     * @param id The ID of the object to remove.
     * @return True if the object was successfully removed, false otherwise.
     */
    bool removeDrawableObject(uint id) { return mApp.removeDrawableObject(id); }

    /**
     * @brief Inserts a drawable object at a specific position in the scene.
     * @param pos The position to insert the object at.
     * @param obj The object to insert.
     * @param applyDefaultRenderSettings Kept for `MeshViewerConcept`
     * compatibility.
     * @return True if the insertion was successful, false otherwise.
     */
    template<vcl::DrawableObjectConcept ObjType>
    bool insertDrawableObject(
        uint                  pos,
        ObjType&&             obj,
        [[maybe_unused]] bool applyDefaultRenderSettings = true)
    {
        return mApp.insertDrawableObject(pos, std::forward<ObjType>(obj));
    }

    /**
     * @brief Inserts a shared_ptr to a drawable object at a specific position
     * in the scene.
     * @param pos The position to insert the object at.
     * @param obj The object to insert.
     * @param applyDefaultRenderSettings Kept for `MeshViewerConcept`
     * compatibility.
     * @return True if the insertion was successful, false otherwise.
     */
    bool insertDrawableObject(
        uint                                 pos,
        std::shared_ptr<vcl::DrawableObject> obj,
        [[maybe_unused]] bool                applyDefaultRenderSettings = true)
    {
        return mApp.insertDrawableObject(pos, std::move(obj));
    }

    /**
     * @brief Clears all drawable objects from the scene.
     */
    void clearDrawableObjects() { mApp.clearDrawableObjects(); }

    template<template<typename> typename EditorT>
    auto pushEditor(bool active = false)
    {
        auto editor = mApp.template pushEditor<EditorT>(active);

        using ToolbarFrameType =
            typename EditorFrameTraits<EditorT, ViewerType>::ToolbarFrameType;
        if constexpr (!std::is_same_v<ToolbarFrameType, void>) {
            mApp.addEditorFrame(std::make_shared<ToolbarFrameType>(editor));
        }

        return editor;
    }

    // automatic update... member function here to satisfy the interface, but
    // does nothing for ImGui backend
    void updateGUI() {}

    LoggerPanel& logger() { return mApp.logger(); }

    void refreshEditors() { mApp.refreshEditors(); }

    Camera<float> camera() const { return mApp.camera(); }

    void setCamera(const Camera<float>& c) { mApp.setCamera(c); }

    void fitScene() { mApp.fitScene(); }

    void fitView() { mApp.fitView(); }

    void show() { mApp.show(); }

    void showMaximized() { mApp.showMaximized(); }

    void setViewerSettings(const ViewerSettings& settings)
    {
        mApp.setViewerSettings(settings);
    }

    const ViewerSettings& viewerSettings() const
    {
        return mApp.viewerSettings();
    }

    /**
     * @brief Changes the current zoom (scale) of the trackball.
     * @param[in] factor: Positive value to zoom in, negative to zoom out.
     */
    void trackballZoom(float factor) { mApp.trackballZoom(factor); }

    /**
     * @brief Pans the current view in the camera coordinate system.
     * @param[in] translation: 3D translation vector.
     */
    void trackballPan(const Point3f& translation)
    {
        mApp.trackballPan(translation);
    }

    /**
     * @brief Rotates the trackball around an arbitrary axis.
     * @param[in] axis: Rotation axis.
     * @param[in] angleRad: Rotation angle in radians.
     */
    void trackballRotate(const Point3f& axis, float angleRad)
    {
        mApp.trackballRotate(axis, angleRad);
    }

    /**
     * @brief Rolls the trackball around the camera view axis.
     * @param[in] angleRad: Rotation angle in radians.
     */
    void trackballRoll(float angleRad) { mApp.trackballRoll(angleRad); }
};

#ifdef VCLIB_WITH_GLFW
using MeshViewer = MeshViewerT<glfw::WindowManager>;
#endif

} // namespace vcl::imgui

#endif // VCL_IMGUI_MESH_VIEWER_H
