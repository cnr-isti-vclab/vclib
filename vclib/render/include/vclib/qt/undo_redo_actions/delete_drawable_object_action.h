// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_QT_UNDO_REDO_ACTIONS_DELETE_DRAWABLE_OBJECT_ACTION_H
#define VCL_QT_UNDO_REDO_ACTIONS_DELETE_DRAWABLE_OBJECT_ACTION_H

#include <vclib/qt/mesh_viewer.h>
#include <vclib/render/undo_redo/delete_drawable_object_action.h>

namespace vcl::qt {

using DeleteDrawableObjectAction = vcl::DeleteDrawableObjectAction<MeshViewer>;

} // namespace vcl::qt

#endif // VCL_QT_UNDO_REDO_ACTIONS_DELETE_DRAWABLE_OBJECT_ACTION_H
