// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_RENDER_UNDO_REDO_RENAME_DRAWABLE_OBJECT_ACTION_H
#define VCL_RENDER_UNDO_REDO_RENAME_DRAWABLE_OBJECT_ACTION_H

#include <vclib/render/concepts/mesh_viewer.h>
#include <vclib/render/drawable/drawable_object.h>

#include <vclib/space/core.h>

#include <memory>
#include <string>
#include <utility>

namespace vcl {

/**
 * @brief Action for undoing/redoing the renaming of a drawable object in any
 * viewer satisfying `MeshViewerConcept`.
 *
 * @tparam MeshViewerT: Viewer type satisfying `vcl::MeshViewerConcept`.
 */
template<MeshViewerConcept MeshViewerT>
class RenameDrawableObjectAction : public UndoRedoAction
{
    MeshViewerT*                    mViewer;
    std::shared_ptr<DrawableObject> mObj;
    std::string                     mStateName;

public:
    RenameDrawableObjectAction(
        MeshViewerT*                    viewer,
        std::shared_ptr<DrawableObject> obj,
        const std::string&              oldName) :
            mViewer(viewer), mObj(std::move(obj)), mStateName(oldName)
    {
    }

    void undo() override { swapState(); }

    void redo() override { swapState(); }

    std::string name() const override { return "Rename Drawable Object"; }

private:
    void swapState()
    {
        if (mObj && mViewer) {
            std::swap(mObj->name(), mStateName);
            mViewer->updateGUI();
        }
    }
};

} // namespace vcl

#endif // VCL_RENDER_UNDO_REDO_RENAME_DRAWABLE_OBJECT_ACTION_H
