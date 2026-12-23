// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VIEWER_H
#define VIEWER_H

#include <vclib/render/concepts/mesh_viewer.h>
#include <vclib/render/concepts/viewer.h>
#include <vclib/render/headless_mesh_viewer.h>
#include <vclib/render/headless_viewer.h>
#include <vclib/render/mesh_viewer.h>

#ifdef VCLIB_WITH_QT
#include <vclib/qt/mesh_viewer.h>
#include <vclib/qt/viewer_widget.h>
#include <vclib/qt/viewer_window.h>
#endif

#ifdef VCLIB_WITH_GLFW
#include <vclib/glfw/viewer_window.h>
#endif

template<typename T>
concept HasAccessibleViewer = requires (T& v) { v.viewer(); };

#ifdef VCLIB_WITH_QT
// the QWidget overloads of update() must not be hidden
template<typename T>
concept HasRectUpdate = requires (T& w) { w.update(QRect()); };
#endif

void viewerStaticAsserts()
{
    using namespace vcl;

    static_assert(
        ViewerConcept<HeadlessViewer>,
        "HeadlessViewer does not satisfy the ViewerConcept");
    static_assert(
        ViewerConcept<const HeadlessViewer>,
        "const HeadlessViewer does not satisfy the ViewerConcept");
    static_assert(
        ViewerConcept<HeadlessViewer&>,
        "HeadlessViewer& does not satisfy the ViewerConcept");
    static_assert(
        ViewerConcept<const HeadlessViewer&>,
        "const HeadlessViewer& does not satisfy the ViewerConcept");
    static_assert(
        ViewerConcept<HeadlessViewer&&>,
        "HeadlessViewer&& does not satisfy the ViewerConcept");

    static_assert(
        MeshViewerConcept<HeadlessMeshViewer>,
        "HeadlessMeshViewer does not satisfy the MeshViewerConcept");
    static_assert(
        MeshViewerConcept<const HeadlessMeshViewer>,
        "const HeadlessMeshViewer does not satisfy the MeshViewerConcept");
    static_assert(
        MeshViewerConcept<HeadlessMeshViewer&>,
        "HeadlessMeshViewer& does not satisfy the MeshViewerConcept");
    static_assert(
        MeshViewerConcept<const HeadlessMeshViewer&>,
        "const HeadlessMeshViewer& does not satisfy the MeshViewerConcept");
    static_assert(
        MeshViewerConcept<HeadlessMeshViewer&&>,
        "HeadlessMeshViewer&& does not satisfy the MeshViewerConcept");

#ifdef VCLIB_WITH_QT
    static_assert(
        ViewerConcept<qt::ViewerWidget>,
        "qt::ViewerWidget does not satisfy the ViewerConcept");
    static_assert(
        ViewerConcept<const qt::ViewerWidget>,
        "const qt::ViewerWidget does not satisfy the ViewerConcept");
    static_assert(
        ViewerConcept<qt::ViewerWidget&>,
        "qt::ViewerWidget& does not satisfy the ViewerConcept");
    static_assert(
        ViewerConcept<const qt::ViewerWidget&>,
        "const qt::ViewerWidget& does not satisfy the ViewerConcept");
    static_assert(
        ViewerConcept<qt::ViewerWidget&&>,
        "qt::ViewerWidget&& does not satisfy the ViewerConcept");
    static_assert(
        HasRectUpdate<qt::ViewerWidget>,
        "qt::ViewerWidget hides QWidget::update(const QRect&)");

    static_assert(
        ViewerConcept<qt::ViewerWindow>,
        "qt::ViewerWindow does not satisfy the ViewerConcept");
    static_assert(
        ViewerConcept<const qt::ViewerWindow>,
        "const qt::ViewerWindow does not satisfy the ViewerConcept");
    static_assert(
        ViewerConcept<qt::ViewerWindow&>,
        "qt::ViewerWindow& does not satisfy the ViewerConcept");
    static_assert(
        ViewerConcept<const qt::ViewerWindow&>,
        "const qt::ViewerWindow& does not satisfy the ViewerConcept");
    static_assert(
        ViewerConcept<qt::ViewerWindow&&>,
        "qt::ViewerWindow&& does not satisfy the ViewerConcept");

    static_assert(
        MeshViewerConcept<qt::MeshViewer>,
        "qt::MeshViewer does not satisfy the MeshViewerConcept");
    static_assert(
        MeshViewerConcept<const qt::MeshViewer>,
        "const qt::MeshViewer does not satisfy the MeshViewerConcept");
    static_assert(
        MeshViewerConcept<qt::MeshViewer&>,
        "qt::MeshViewer& does not satisfy the MeshViewerConcept");
    static_assert(
        MeshViewerConcept<const qt::MeshViewer&>,
        "const qt::MeshViewer& does not satisfy the MeshViewerConcept");
    static_assert(
        MeshViewerConcept<qt::MeshViewer&&>,
        "qt::MeshViewer&& does not satisfy the MeshViewerConcept");

#ifdef VCLIB_WITH_IMGUI
    using ImGuiQtViewer = MeshViewerT<MeshViewerType::IMGUI_QT>;
    static_assert(MeshViewerConcept<ImGuiQtViewer>);
    static_assert(MeshViewerConcept<const ImGuiQtViewer>);
    static_assert(MeshViewerConcept<ImGuiQtViewer&>);
    static_assert(MeshViewerConcept<const ImGuiQtViewer&>);
    static_assert(MeshViewerConcept<ImGuiQtViewer&&>);
    static_assert(
        detail::toApplicationType(MeshViewerType::IMGUI_QT) ==
        vcl::ApplicationType::QT);
#endif
#endif

#ifdef VCLIB_WITH_GLFW
    static_assert(
        ViewerConcept<glfw::ViewerWindow>,
        "glfw::ViewerWindow does not satisfy the ViewerConcept");
    static_assert(
        ViewerConcept<const glfw::ViewerWindow>,
        "const glfw::ViewerWindow does not satisfy the ViewerConcept");
    static_assert(
        ViewerConcept<glfw::ViewerWindow&>,
        "glfw::ViewerWindow& does not satisfy the ViewerConcept");
    static_assert(
        ViewerConcept<const glfw::ViewerWindow&>,
        "const glfw::ViewerWindow& does not satisfy the ViewerConcept");
    static_assert(
        ViewerConcept<glfw::ViewerWindow&&>,
        "glfw::ViewerWindow&& does not satisfy the ViewerConcept");

#ifdef VCLIB_WITH_IMGUI
    static_assert(
        MeshViewerConcept<imgui::MeshViewer>,
        "imgui::MeshViewer does not satisfy the MeshViewerConcept");
    static_assert(
        MeshViewerConcept<const imgui::MeshViewer>,
        "const imgui::MeshViewer does not satisfy the MeshViewerConcept");
    static_assert(
        MeshViewerConcept<imgui::MeshViewer&>,
        "imgui::MeshViewer& does not satisfy the MeshViewerConcept");
    static_assert(
        MeshViewerConcept<const imgui::MeshViewer&>,
        "const imgui::MeshViewer& does not satisfy the MeshViewerConcept");
    static_assert(
        MeshViewerConcept<imgui::MeshViewer&&>,
        "imgui::MeshViewer&& does not satisfy the MeshViewerConcept");
    static_assert(
        HasAccessibleViewer<imgui::MeshViewer>,
        "viewer() is not accessible on a non-const imgui::MeshViewer");
#endif
#endif
}

#endif // VIEWER_H
