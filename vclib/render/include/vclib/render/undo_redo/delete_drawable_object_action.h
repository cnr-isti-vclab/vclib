// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_RENDER_UNDO_REDO_DELETE_DRAWABLE_OBJECT_ACTION_H
#define VCL_RENDER_UNDO_REDO_DELETE_DRAWABLE_OBJECT_ACTION_H

#include <vclib/render/concepts/mesh_viewer.h>
#include <vclib/render/drawable/drawable_object.h>

#include <vclib/space/core.h>

#include <algorithm>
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

public:
    DeleteDrawableObjectAction(
        MeshViewerT*                    viewer,
        uint                            index,
        std::shared_ptr<DrawableObject> obj) :
            mViewer(viewer), mIndex(index), mObj(std::move(obj))
    {
    }

    void undo() override
    {
        if (!mViewer || !mObj)
            return;

        if (findObjectIndex() != UINT_NULL)
            return;

        const uint insertPos =
            std::min(mIndex, mViewer->drawableObjectsCount());
        if (mViewer->insertDrawableObject(insertPos, mObj, false)) {
            mIndex = insertPos;
        }
    }

    void redo() override
    {
        if (!mViewer || !mObj)
            return;

        const uint idx = findObjectIndex();
        if (idx != UINT_NULL && mViewer->removeDrawableObject(idx)) {
            mIndex = idx;
        }
    }

    std::string name() const override { return "Delete Drawable Object"; }

private:
    uint findObjectIndex() const
    {
        const auto& objects = mViewer->drawableObjects();
        for (uint i = 0; i < objects.size(); ++i) {
            if (objects.at(i).get() == mObj.get()) {
                return i;
            }
        }
        return UINT_NULL;
    }
};

} // namespace vcl

#endif // VCL_RENDER_UNDO_REDO_DELETE_DRAWABLE_OBJECT_ACTION_H
