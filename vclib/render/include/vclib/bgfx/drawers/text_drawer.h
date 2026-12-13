// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_DRAWERS_TEXT_DRAWER_H
#define VCL_BGFX_DRAWERS_TEXT_DRAWER_H

#include <vclib/bgfx/text/text_view.h>
#include <vclib/render/drawers/plain_drawer.h>

namespace vcl {

template<typename DerivedRenderApp>
class TextDrawer : public PlainDrawer<DerivedRenderApp>
{
    TextView mTextView;

public:
    using PlainDrawer<DerivedRenderApp>::PlainDrawer;

    // Every bgfx window manager calls it at the end of the viewer constructor:
    // the text member functions can be used once the viewer is constructed.
    void onInit(uint) override final
    {
        const Point2<uint> size = DerivedRenderApp::DRW::canvasSize(derived());
        mTextView.init(size.x(), size.y());
    }

    // the text buffers are destroyed while bgfx is initialized, also when the
    // viewer outlives its application
    void onClose() override final { mTextView.destroy(); }

    void onResize(uint width, uint height) override final
    {
        mTextView.resize(width, height);
    }

    void onDraw(uint viewId) override final
    {
        auto fbh = DerivedRenderApp::DRW::canvasFrameBuffer(derived());
        mTextView.frame(viewId, fbh);
    }

    // text
    void enableText(bool b = true) { mTextView.enableText(b); }

    bool isTextEnabled() const { return mTextView.isTextEnabled(); }

    void setTextFont(VclFont::Enum font, uint fontSize)
    {
        mTextView.setTextFont(font, fontSize);
    }

    void setTextFont(const std::string& fontName, uint fontSize)
    {
        mTextView.setTextFont(fontName, fontSize);
    }

    void clearText() { mTextView.clearText(); }

    void appendStaticText(
        const Point2f&     pos,
        const std::string& text,
        const Color&       color = Color::Black)
    {
        mTextView.appendStaticText(pos, text, color);
    }

    void appendTransientText(
        const Point2f&     pos,
        const std::string& text,
        const Color&       color = Color::Black)
    {
        mTextView.appendTransientText(pos, text, color);
    }

private:
    auto* derived() { return static_cast<DerivedRenderApp*>(this); }

    const auto* derived() const
    {
        return static_cast<const DerivedRenderApp*>(this);
    }
};

} // namespace vcl

#endif // VCL_BGFX_DRAWERS_TEXT_DRAWER_H
