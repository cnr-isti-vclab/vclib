// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bgfx/text/text_view.h>

#include <vclib/bgfx/context.h>

#include <bx/math.h>

namespace vcl {

TextView::TextView()
{
}

TextView::~TextView()
{
    destroy();
}

void TextView::init()
{
    const bx::Vec3 at  = {0.0f, 0.0f, 0.0f};
    const bx::Vec3 eye = {0.0f, 0.0f, -1.0f};

    bx::mtxLookAt(mTextViewMatrix, eye, at);

    mTextManager.init();

    mTextManager.setCurrentFont(VclFont::DROID_SANS, 20);
}

void TextView::enableText(bool b)
{
    if (mTextEnabled == b)
        return;

    mTextEnabled = b;
    if (!b) {
        // after the context shutdown, the view ids are already gone
        if (Context::isInitialized()) {
            auto& ctx = Context::instance();
            for (auto& pair : mViews) {
                ctx.releaseViewId(pair.second);
            }
        }
        mViews.clear();
    }
}

void TextView::destroy()
{
    enableText(false);
    mTextManager.destroy();
}

bool TextView::isTextEnabled() const
{
    return mTextEnabled;
}

void TextView::setTextFont(VclFont::Enum font, uint fontSize)
{
    mTextManager.setCurrentFont(font, fontSize);
}

void TextView::setTextFont(const std::string& fontName, uint fontSize)
{
    mTextManager.setCurrentFont(fontName, fontSize);
}

void TextView::clearText()
{
    mTextManager.clear();
}

void TextView::appendStaticText(
    const Point2f&     pos,
    const std::string& text,
    const Color&       color)
{
    mTextManager.appendStaticText(pos, text, color);
}

void TextView::appendTransientText(
    const Point2f&     pos,
    const std::string& text,
    const Color&       color)
{
    mTextManager.appendTransientText(pos, text, color);
}

void TextView::frame(
    bgfx::ViewId            parentViewId,
    bgfx::FrameBufferHandle fbh,
    const CanvasViewport&   viewport)
{
    if (!isTextEnabled() || viewport.empty())
        return;

    auto&        ctx = Context::instance();
    bgfx::ViewId myView;

    auto it = mViews.find(parentViewId);
    if (it == mViews.end()) {
        myView               = ctx.requestViewId();
        mViews[parentViewId] = myView;
    }
    else {
        myView = it->second;
    }

    bgfx::setViewFrameBuffer(myView, fbh);
    bgfx::setViewRect(
        myView,
        uint16_t(viewport.x),
        uint16_t(viewport.y),
        uint16_t(viewport.width),
        uint16_t(viewport.height));
    bgfx::touch(myView);

    updateProjMatrix(viewport.width, viewport.height);
    bgfx::setViewTransform(myView, mTextViewMatrix, mTextProjMatrix);

    mTextManager.submit(myView);
}

void TextView::updateProjMatrix(uint width, uint height)
{
    const bgfx::Caps* caps = bgfx::getCaps();
    bx::mtxOrtho(
        mTextProjMatrix,
        0.0f,
        float(width),
        float(height),
        0.0f,
        0.0f,
        100.0f,
        0.0f,
        caps->homogeneousDepth);
}

} // namespace vcl
