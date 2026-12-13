// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_QT_DETAIL_CONTEXT_RESTORER_H
#define VCL_QT_DETAIL_CONTEXT_RESTORER_H

#include <QOpenGLContext>
#include <QPointer>
#include <QSurface>

namespace vcl::qt::detail {

// Makes the context that was current at its construction current again at its
// destruction, also when an exception is thrown, if both the context and its
// surface are still alive. Otherwise, no context is left current.
class ContextRestorer
{
    QPointer<QOpenGLContext> mPrevious = QOpenGLContext::currentContext();
    QSurface* mSurface = mPrevious ? mPrevious->surface() : nullptr;
    // the Qt surfaces (QWindow, QOffscreenSurface) are QObjects
    QPointer<QObject> mSurfaceObject = dynamic_cast<QObject*>(mSurface);

public:
    ContextRestorer() = default;

    ContextRestorer(const ContextRestorer&)            = delete;
    ContextRestorer& operator=(const ContextRestorer&) = delete;

    ~ContextRestorer()
    {
        if (mPrevious && mSurfaceObject && mPrevious->makeCurrent(mSurface))
            return;
        if (QOpenGLContext* current = QOpenGLContext::currentContext())
            current->doneCurrent();
    }
};

} // namespace vcl::qt::detail

#endif // VCL_QT_DETAIL_CONTEXT_RESTORER_H
