// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_RENDER_UNDO_REDO_DELETE_DRAWABLE_OBJECT_ACTION_H
#define VCL_RENDER_UNDO_REDO_DELETE_DRAWABLE_OBJECT_ACTION_H

#include <vclib/render/concepts/mesh_viewer.h>
#include <vclib/render/drawable/drawable_object.h>

#include <vclib/space/core.h>

#include <memory>
#include <string>
#include <utility>

namespace vcl {

/**
 * @brief Action for undoing/redoing the deletion of a drawable object in any
 * viewer satisfying `MeshViewerConcept`.
 *
 * @tparam MeshViewerT: Viewer type satisfying `vcl::MeshViewerConcept`.
 */
template<MeshViewerConcept MeshViewerT>
class DeleteDrawableObjectAction : public UndoRedoAction
{
    MeshViewerT*                    mViewer;
    uint                            mIndex;
    std::shared_ptr<DrawableObject> mObj;
    bool                            mIsDeleted = true;

public:
    DeleteDrawableObjectAction(
        MeshViewerT*                    viewer,
        uint                            index,
        std::shared_ptr<DrawableObject> obj) :
            mViewer(viewer), mIndex(index), mObj(std::move(obj))
    {
    }

    void undo() override { toggleState(); }

    void redo() override { toggleState(); }

    std::string name() const override { return "Delete Drawable Object"; }

private:
    void toggleState()
    {
        if (!mViewer || !mObj)
            return;

        if (mIsDeleted) {
            mViewer->insertDrawableObject(mIndex, mObj);
            mIsDeleted = false;
        }
        else {
            mViewer->removeDrawableObject(mIndex);
            mIsDeleted = true;
        }
    }
};

} // namespace vcl

#endif // VCL_RENDER_UNDO_REDO_DELETE_DRAWABLE_OBJECT_ACTION_H
