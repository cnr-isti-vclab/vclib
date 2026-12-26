// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_QT_MESH_VIEWER_H
#define VCL_QT_MESH_VIEWER_H

#include "gui/drawable_object_vector_tree.h"
#include "gui/settings_dialog/editor_settings_tab_impl.h"
#include "gui/settings_dialog/settings_dialog_data.h"
#include "gui/text_edit_logger.h"
#include "gui/toolbar_frames.h"

#include <vclib/qt/mesh_viewer_render_app.h>
#include <vclib/render/concepts/drawable_object.h>
#include <vclib/render/drawable/drawable_mesh.h>
#include <vclib/render/drawable/drawable_object_vector.h>
#include <vclib/render/editors.h>
#include <vclib/render/settings.h>
#include <vclib/render/settings/render_settings_io.h>
#include <vclib/render/settings/viewer_settings.h>

#include <vclib/base.h>

#include <nlohmann/json.hpp>

#include <QMainWindow>

#include <ranges>

class QDockWidget;

namespace vcl::qt {

namespace Ui {
class MeshViewer;
} // namespace Ui

class ViewerSettingsFrame;

class MeshViewer : public QMainWindow
{
    Q_OBJECT

    Ui::MeshViewer* mUI;

    ViewerSettingsFrame* mViewerSettingsFrame      = nullptr;
    QDockWidget*         mViewerSettingsDockWidget = nullptr;

    QAction* mSpacerAction = nullptr;

    std::shared_ptr<vcl::DrawableObjectVector> mDrawableObjectVector;

    /** @brief Stores settings tabs data to pass to SettingsDialog */
    SettingsDialogData mSettingsData;

    std::string mSettingsFilePath;

    MeshRenderSettings mDefaultMeshRenderSettings;

public:
    /** @brief Type alias for the specific ViewerApp */
    using ViewerType = MeshViewerRenderApp::ViewerType;

    explicit MeshViewer(
        QWidget*           parent           = nullptr,
        const std::string& settingsFilePath = "");
    ~MeshViewer();

    const std::string& settingsFilePath() const { return mSettingsFilePath; }

    void setSettingsFilePath(const std::string& path)
    {
        mSettingsFilePath = path;
    }

    /**
     * @brief Returns the ID of the currently selected drawable object.
     */
    uint selectedDrawableObject() const;

    /**
     * @brief Returns a shared pointer to the i-th drawable object.
     * @param i The index of the object.
     */
    std::shared_ptr<vcl::DrawableObject> drawableObject(uint i);

    /**
     * @brief Returns a const shared pointer to the i-th drawable object.
     * @param i The index of the object.
     */
    std::shared_ptr<const vcl::DrawableObject> drawableObject(uint i) const;

    /**
     * @brief Returns the number of drawable objects currently in the scene.
     */
    uint drawableObjectsCount() const;

    /**
     * @brief Returns a const reference to the underlying DrawableObjectVector.
     */
    const vcl::DrawableObjectVector& drawableObjects() const;

    /**
     * @brief Adds a drawable object to the end of the scene.
     * @param[in] obj: The object to add.
     * @param[in] applyDefaultRenderSettings: If true, applies the viewer's
     * default mesh render settings to the added object.
     * @return The ID assigned to the new object.
     */
    template<vcl::DrawableObjectConcept ObjType>
    uint pushDrawableObject(
        ObjType&& obj,
        bool      applyDefaultRenderSettings = true)
    {
        uint id = viewer().pushDrawableObject(std::forward<ObjType>(obj));
        if (applyDefaultRenderSettings) {
            vcl::applyDefaultMeshRenderSettings(
                viewer().drawableObjectVector().at(id),
                mDefaultMeshRenderSettings);
        }
        updateGUI();
        return id;
    }

    /**
     * @brief Adds a shared_ptr to a drawable object to the end of the scene.
     * @param[in] obj: The object to add.
     * @param[in] applyDefaultRenderSettings: If true, applies the viewer's
     * default mesh render settings to the added object.
     * @return The ID assigned to the new object.
     */
    uint pushDrawableObject(
        std::shared_ptr<vcl::DrawableObject> obj,
        bool                                 applyDefaultRenderSettings = true)
    {
        uint id = viewer().pushDrawableObject(std::move(obj));
        if (applyDefaultRenderSettings) {
            vcl::applyDefaultMeshRenderSettings(
                viewer().drawableObjectVector().at(id),
                mDefaultMeshRenderSettings);
        }
        updateGUI();
        return id;
    }

    /**
     * @brief Adds a collection/range of drawable objects to the end of the
     * scene.
     * @param[in] objs: The range of objects to add.
     * @param[in] applyDefaultRenderSettings: If true, applies the viewer's
     * default mesh render settings to each added object.
     * @return The starting ID assigned to the new objects.
     */
    template<typename R>
    requires std::ranges::input_range<R>
    uint pushDrawableObjects(
        R&&  objs,
        bool applyDefaultRenderSettings = true)
    {
        uint startId = viewer().pushDrawableObjects(std::forward<R>(objs));
        if (applyDefaultRenderSettings) {
            auto& drawList = viewer().drawableObjectVector();
            for (uint i = startId; i < drawList.size(); ++i) {
                vcl::applyDefaultMeshRenderSettings(
                    drawList.at(i), mDefaultMeshRenderSettings);
            }
        }
        updateGUI();
        return startId;
    }

    /**
     * @brief Removes a drawable object from the scene by its ID.
     * @param[in] id: The ID of the object to remove.
     * @return True if the object was successfully removed, false otherwise.
     */
    bool removeDrawableObject(uint id);

    /**
     * @brief Inserts a drawable object at a specific position in the scene.
     * @param[in] pos: The position to insert the object at.
     * @param[in] obj: The object to insert.
     * @param[in] applyDefaultRenderSettings: If true, applies the viewer's
     * default mesh render settings to the inserted object.
     * @return True if the insertion was successful, false otherwise.
     */
    template<vcl::DrawableObjectConcept ObjType>
    bool insertDrawableObject(
        uint      pos,
        ObjType&& obj,
        bool      applyDefaultRenderSettings = true)
    {
        bool success =
            viewer().insertDrawableObject(pos, std::forward<ObjType>(obj));
        if (success) {
            if (applyDefaultRenderSettings) {
                vcl::applyDefaultMeshRenderSettings(
                    viewer().drawableObjectVector().at(pos),
                    mDefaultMeshRenderSettings);
            }
            updateGUI();
        }
        return success;
    }

    /**
     * @brief Inserts a shared_ptr to a drawable object at a specific position
     * in the scene.
     * @param[in] pos: The position to insert the object at.
     * @param[in] obj: The object to insert.
     * @param[in] applyDefaultRenderSettings: If true, applies the viewer's
     * default mesh render settings to the inserted object.
     * @return True if the insertion was successful, false otherwise.
     */
    bool insertDrawableObject(
        uint                                 pos,
        std::shared_ptr<vcl::DrawableObject> obj,
        bool                                 applyDefaultRenderSettings = true)
    {
        bool success = viewer().insertDrawableObject(pos, std::move(obj));
        if (success) {
            if (applyDefaultRenderSettings) {
                vcl::applyDefaultMeshRenderSettings(
                    viewer().drawableObjectVector().at(pos),
                    mDefaultMeshRenderSettings);
            }
            updateGUI();
        }
        return success;
    }

    /**
     * @brief Clears all drawable objects from the scene.
     */
    void clearDrawableObjects();

    template<template<typename> typename EditorT>
    auto pushEditor(bool active = false)
    {
        const nlohmann::json j =
            vcl::loadRenderSettingsJson(mSettingsFilePath);

        auto editor = viewer().template pushEditor<EditorT>(active, j);

        if constexpr (std::is_same_v<
                          EditorT<ViewerType>,
                          vcl::ObjectSelectorEditor<ViewerType>>) {
            editor->setOnObjectSelectedFunction([this](uint id) {
                drawableObjectVectorTree().setSelectedItem(id);
            });
        }

        // Store editor for settings dialog if it has a settings frame
        using SettingsFrame =
            typename EditorFrameTraits<EditorT, ViewerType>::SettingsFrameType;
        if constexpr (!std::is_same_v<SettingsFrame, void>) {
            mSettingsData.addTab(
                std::make_shared<
                    EditorSettingsTabImpl<EditorT<ViewerType>, SettingsFrame>>(
                    editor, QString::fromStdString(editor->name())));
        }

        using ToolbarFrameType =
            typename EditorFrameTraits<EditorT, ViewerType>::ToolbarFrameType;
        if constexpr (!std::is_same_v<ToolbarFrameType, void>) {
            addEditorFrame(new ToolbarFrameType(editor));
        }

        return editor;
    }

    void refreshEditors();

    TextEditLogger& logger();

    void setDrawVectorIconFunction(
        const DrawableObjectVectorTree::IconFunction& f);

    Camera<float> camera() const;

    void setCamera(const Camera<float>& c);

    // void showRenderModeSelector(bool show);

    void setViewerSettings(const ViewerSettings& settings);

    const ViewerSettings& viewerSettings() const;

    void setRightAreaVisible(bool visible);

    bool isRightAreaVisible() const;

    /**
     * @brief Changes the current zoom (scale) of the trackball.
     * @param[in] factor: Positive value to zoom in, negative to zoom out.
     */
    void trackballZoom(float factor) { viewer().trackballZoom(factor); }

    /**
     * @brief Pans the current view in the camera coordinate system.
     * @param[in] translation: 3D translation vector.
     */
    void trackballPan(const Point3f& translation)
    {
        viewer().trackballPan(translation);
    }

    /**
     * @brief Rotates the trackball around an arbitrary axis.
     * @param[in] axis: Rotation axis.
     * @param[in] angleRad: Rotation angle in radians.
     */
    void trackballRotate(const Point3f& axis, float angleRad)
    {
        viewer().trackballRotate(axis, angleRad);
    }

    /**
     * @brief Rolls the trackball around the camera view axis.
     * @param[in] angleRad: Rotation angle in radians.
     */
    void trackballRoll(float angleRad) { viewer().trackballRoll(angleRad); }

public slots:
    void fitScene();

    void fitView();

    void updateGUI();

    void loadCameraView();

    void saveCameraView();

protected:
    MeshViewerRenderApp& viewer() const;

    DrawableObjectVectorTree& drawableObjectVectorTree() const;

    void addEditorFrame(QWidget* frame);

    void addSettingsTab(std::shared_ptr<SettingsDialogTab> tab)
    {
        mSettingsData.addTab(std::move(tab));
    }

private:
    void setupSettingsButton();

private slots:
    void visibilityDrawableObjectChanged();

    void selectedDrawableObjectChanged(uint i);

    void meshRenderSettingsUpdated();

    void applyToAllToggled(bool checked);

    void renderModeChanged();

    void openSettings();
};

} // namespace vcl::qt

#endif // VCL_QT_MESH_VIEWER_H
