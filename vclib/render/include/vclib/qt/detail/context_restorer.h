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

namespace vcl::qt::detail {

// Makes the context that was current at its construction current again at its
// destruction, also when an exception is thrown, after releasing the given
// context if it is current. A previous context destroyed in the meantime (with
// its surface) is not restored: no context is left current.
class ContextRestorer
{
    QOpenGLContext*          mContext;
    QPointer<QOpenGLContext> mPrevious = QOpenGLContext::currentContext();
    QSurface* mPreviousSurface = mPrevious ? mPrevious->surface() : nullptr;

public:
    explicit ContextRestorer(QOpenGLContext* context) : mContext(context) {}

    ContextRestorer(const ContextRestorer&)            = delete;
    ContextRestorer& operator=(const ContextRestorer&) = delete;

    ~ContextRestorer()
    {
        if (mContext && QOpenGLContext::currentContext() == mContext)
            mContext->doneCurrent();
        if (mPrevious && mPreviousSurface)
            mPrevious->makeCurrent(mPreviousSurface);
    }
};

} // namespace vcl::qt::detail

#endif // VCL_QT_DETAIL_CONTEXT_RESTORER_H
