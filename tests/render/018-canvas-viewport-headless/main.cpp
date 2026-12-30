// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/algorithms/mesh.h>
#include <vclib/bgfx/context.h>
#include <vclib/bgfx/drawers/text_drawer.h>
#include <vclib/bgfx/screenspace/overlay/screenspace_box.h>
#include <vclib/meshes.h>
#include <vclib/render/application.h>
#include <vclib/render/canvas.h>
#include <vclib/render/drawable/drawable_mesh.h>
#include <vclib/render/drawable/drawable_object_vector.h>
#include <vclib/render/drawers/event_drawer.h>
#include <vclib/render/drawers/plain_drawer.h>
#include <vclib/render/drawers/viewer_drawer.h>
#include <vclib/render/headless_manager.h>
#include <vclib/render/render_app.h>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <vector>

namespace {

template<typename App>
class ViewportManager : public vcl::HeadlessManager<App>
{
    using Base = vcl::HeadlessManager<App>;

    vcl::uint mUpdateCount = 0;

public:
    using Base::Base;

    void update()
    {
        ++mUpdateCount;
        Base::update();
    }

    vcl::uint updateCount() const { return mUpdateCount; }

    void resetUpdateCount() { mUpdateCount = 0; }

    void resizeWindow(vcl::uint width, vcl::uint height)
    {
        App::WM::resize(app(), width, height);
    }

    void setCanvasSurface(const vcl::CanvasSurface& surface)
    {
        App::WM::setSurface(app(), surface);
    }

    void frameSubmitted(uint32_t frame)
    {
        App::WM::frameSubmitted(app(), frame);
    }

    void paintOnce() { App::WM::paint(app()); }

    vcl::CanvasViewport canvasViewport() const
    {
        return App::WM::canvasViewport(app());
    }

    const vcl::CanvasSurface& canvasSurface() const
    {
        return App::WM::canvasSurface(app());
    }

    bool canvasSubmitsFrame() const
    {
        return App::WM::canvasSubmitsFrame(app());
    }

    void mouseMove(double x, double y) { App::WM::mouseMove(app(), x, y); }

    void mousePress(double x, double y)
    {
        App::WM::mousePress(app(), vcl::MouseButton::LEFT, x, y);
    }

    void mouseRelease(double x, double y)
    {
        App::WM::mouseRelease(app(), vcl::MouseButton::LEFT, x, y);
    }

    void mouseDoubleClick(double x, double y)
    {
        App::WM::mouseDoubleClick(app(), vcl::MouseButton::LEFT, x, y);
    }

private:
    App* app() { return static_cast<App*>(this); }

    const App* app() const { return static_cast<const App*>(this); }
};

// Sets the viewport, that changes at the next paint.
template<typename App>
class ViewportDrawer : public vcl::PlainDrawer<App>
{
protected:
    using vcl::PlainDrawer<App>::derived;

public:
    using vcl::PlainDrawer<App>::PlainDrawer;

    void setCanvasViewport(const std::optional<vcl::CanvasViewport>& vp)
    {
        App::DRW::setCanvasViewport(derived(), vp);
    }

    vcl::Point2<vcl::uint> canvasSize() const
    {
        return App::DRW::canvasSize(derived());
    }
};

// Draws two halves of the canvas in the same paint, each with its own view.
template<typename App>
class SplitScreenDrawer : public vcl::PlainDrawer<App>
{
    std::array<bgfx::ViewId, 2> mViews = {BGFX_INVALID_VIEW, BGFX_INVALID_VIEW};

protected:
    using vcl::PlainDrawer<App>::derived;

public:
    using vcl::PlainDrawer<App>::PlainDrawer;

    void onInit(vcl::uint) override
    {
        for (bgfx::ViewId& view : mViews)
            view = vcl::Context::instance().requestViewId();
    }

    void onClose() override
    {
        for (bgfx::ViewId view : mViews)
            vcl::Context::instance().releaseViewId(view);
    }

    void onDraw(vcl::uint) override
    {
        using DRW = App::DRW;

        const auto      size  = DRW::canvasSize(derived());
        const vcl::uint half  = size.x() / 2;
        const uint32_t  RED   = 0xff0000ff;
        const uint32_t  GREEN = 0x00ff00ff;

        drawHalf(mViews[0], {0, 0, half, size.y()}, RED);
        drawHalf(mViews[1], {half, 0, size.x() - half, size.y()}, GREEN);
    }

private:
    void drawHalf(
        bgfx::ViewId           view,
        const vcl::CanvasRect& half,
        uint32_t               color)
    {
        const vcl::CanvasRect rect =
            App::DRW::canvasFrameBufferRect(derived(), half);

        bgfx::setViewFrameBuffer(view, App::DRW::canvasFrameBuffer(derived()));
        bgfx::setViewRect(view, rect.x, rect.y, rect.width, rect.height);
        bgfx::setViewClear(view, BGFX_CLEAR_COLOR, color);
        bgfx::touch(view);
    }
};

template<typename App>
class ClearAndProbeDrawer : public vcl::PlainDrawer<App>
{
protected:
    using vcl::PlainDrawer<App>::derived;

public:
    using vcl::PlainDrawer<App>::PlainDrawer;

    vcl::Point2<vcl::uint> lastResize = {0, 0};
    vcl::uint              resizes    = 0;

    // called at each onDraw
    std::function<void()> duringDraw;

    void onDraw(vcl::uint) override
    {
        if (duringDraw)
            duringDraw();
    }

    vcl::uint canvasViewId() const { return App::DRW::canvasViewId(derived()); }

    void setClearColor(const vcl::Color& color)
    {
        App::DRW::setCanvasDefaultClearColor(derived(), color);
    }

    void onResize(vcl::uint width, vcl::uint height) override
    {
        lastResize = {width, height};
        ++resizes;
    }

    bool requestDepth(
        const vcl::Point2i&                      pt,
        vcl::ReadBufferTypes::CallbackReadBuffer cb)
    {
        return App::DRW::readDepth(derived(), pt, cb);
    }

    bool requestId(
        const vcl::Point2i&                      pt,
        vcl::ReadBufferTypes::CallbackReadBuffer cb,
        vcl::uint                                radius = 0)
    {
        return App::DRW::readId(derived(), pt, cb, radius);
    }
};

template<typename App>
class ScreenSpaceBoxDrawer : public vcl::PlainDrawer<App>
{
    vcl::ScreenSpaceBox mBox;

protected:
    using vcl::PlainDrawer<App>::derived;

public:
    using vcl::PlainDrawer<App>::PlainDrawer;

    void onInit(vcl::uint) override { mBox.init(); }

    void onClose() override { mBox.destroy(); }

    void onDraw(vcl::uint viewId) override { mBox.draw(viewId); }

    void setBox(const vcl::Box2d& box) { mBox.setBox(box); }

    void setBoxColor(const vcl::Color& color) { mBox.setColor(color); }

    void setClearColor(const vcl::Color& color)
    {
        App::DRW::setCanvasDefaultClearColor(derived(), color);
    }
};

// Stores the mouse positions received, in order.
template<typename App>
class MouseProbeDrawer : public vcl::EventDrawer<App>
{
public:
    using vcl::EventDrawer<App>::EventDrawer;

    std::vector<vcl::Point2d> positions;

    bool onMouseMove(double x, double y, const vcl::KeyModifiers&) override
    {
        return store(x, y);
    }

    bool onMousePress(
        vcl::MouseButton::Enum,
        double x,
        double y,
        const vcl::KeyModifiers&) override
    {
        return store(x, y);
    }

    bool onMouseRelease(
        vcl::MouseButton::Enum,
        double x,
        double y,
        const vcl::KeyModifiers&) override
    {
        return store(x, y);
    }

    bool onMouseDoubleClick(
        vcl::MouseButton::Enum,
        double x,
        double y,
        const vcl::KeyModifiers&) override
    {
        return store(x, y);
    }

private:
    bool store(double x, double y)
    {
        positions.push_back({x, y});
        return false;
    }
};

// Reads back a BGRA8 render-target texture into top-left-origin Color pixels.
std::vector<vcl::Color> readBackBGRA8Texture(
    bgfx::TextureHandle srcTex,
    vcl::uint           width,
    vcl::uint           height)
{
    REQUIRE(bgfx::isValid(srcTex));
    REQUIRE(width > 0);
    REQUIRE(height > 0);

    bgfx::TextureHandle readTex = bgfx::createTexture2D(
        uint16_t(width),
        uint16_t(height),
        false,
        1,
        vcl::Context::DEFAULT_COLOR_FORMAT,
        BGFX_TEXTURE_BLIT_DST | BGFX_TEXTURE_READ_BACK |
            BGFX_SAMPLER_MIN_POINT | BGFX_SAMPLER_MAG_POINT |
            BGFX_SAMPLER_MIP_POINT | BGFX_SAMPLER_U_CLAMP |
            BGFX_SAMPLER_V_CLAMP);
    REQUIRE(bgfx::isValid(readTex));

    auto&              ctx    = vcl::Context::instance();
    const bgfx::ViewId viewId = ctx.requestViewId(false);
    REQUIRE(ctx.isValidViewId(viewId));

    std::vector<uint8_t> raw(width * height * 4, 0);

    bgfx::TextureRegion dstRegion;
    dstRegion.handle = readTex;
    bgfx::TextureRegion srcRegion;
    srcRegion.handle = srcTex;
    bgfx::blit(viewId, dstRegion, srcRegion);

    bgfx::TextureRegion readRegion;
    readRegion.handle           = readTex;
    const uint32_t readyFrame   = bgfx::read(readRegion, raw.data());

    uint32_t currFrame = 0;
    for (int i = 0; i < 16 && currFrame < readyFrame; ++i) {
        currFrame = bgfx::frame();
    }
    REQUIRE(currFrame >= readyFrame);

    bgfx::destroy(readTex);
    ctx.releaseViewId(viewId);
    bgfx::frame();
    bgfx::frame();

    const bool              originBottomLeft = bgfx::getCaps()->originBottomLeft;
    std::vector<vcl::Color> pixels(width * height);
    for (vcl::uint y = 0; y < height; ++y) {
        const vcl::uint srcY = originBottomLeft ? (height - 1 - y) : y;
        for (vcl::uint x = 0; x < width; ++x) {
            const size_t idx = (size_t(srcY) * width + x) * 4;
            // BGRA8 byte order: [B, G, R, A]
            pixels[size_t(y) * width + x] =
                vcl::Color(raw[idx + 2], raw[idx + 1], raw[idx + 0], raw[idx + 3]);
        }
    }
    return pixels;
}

vcl::Color pixelAt(
    const std::vector<vcl::Color>& pixels,
    vcl::uint                      width,
    vcl::uint                      x,
    vcl::uint                      y)
{
    return pixels[size_t(y) * width + x];
}

using PlainViewportApp = vcl::RenderApp<
    ViewportManager,
    vcl::Canvas,
    ViewportDrawer,
    ClearAndProbeDrawer>;

using MouseViewportApp = vcl::
    RenderApp<ViewportManager, vcl::Canvas, ViewportDrawer, MouseProbeDrawer>;

using OverlayViewportApp = vcl::RenderApp<
    ViewportManager,
    vcl::Canvas,
    ViewportDrawer,
    ScreenSpaceBoxDrawer,
    vcl::TextDrawer>;

using ViewerViewportApp = vcl::RenderApp<
    ViewportManager,
    vcl::Canvas,
    vcl::ViewerDrawer,
    ViewportDrawer,
    vcl::TextDrawer,
    ClearAndProbeDrawer>;

using SplitScreenApp =
    vcl::RenderApp<ViewportManager, vcl::Canvas, SplitScreenDrawer>;

// The viewer shows a sphere on the given background.
void setSphereScene(ViewerViewportApp& viewer, const vcl::Color& background)
{
    auto drawList = std::make_shared<vcl::DrawableObjectVector>();
    auto sphere   = vcl::createSphereSpherifiedCube<vcl::TriMesh>(
        vcl::Sphered(vcl::Point3d(0, 0, 0), 1.0), 8);
    vcl::updateFaceNormals(sphere);
    vcl::updateVertexNormalsFromFaceNormals(sphere);
    vcl::updateBoundingBox(sphere);
    drawList->pushBack(vcl::DrawableMesh<vcl::TriMesh>(std::move(sphere)));
    viewer.setDrawableObjectVector(drawList);
    viewer.fitScene();
    viewer.setBackgroundColor(background);
}

} // namespace

TEST_CASE("CanvasSurface state transitions, ownership, and error handling")
{
    vcl::HeadlessApplication app;
    PlainViewportApp         canvas("Surface Transitions", 128, 96);

    REQUIRE(canvas.canvasSurface().isOffscreen());
    REQUIRE(canvas.canvasSubmitsFrame());
    REQUIRE(canvas.canvasViewport() == vcl::CanvasViewport {0, 0, 128, 96});
    const bgfx::TextureHandle initialTex = canvas.colorTexture();
    REQUIRE(bgfx::isValid(initialTex));

    // Changing only who submits the frame keeps the existing FBO intact.
    canvas.setCanvasSurface(vcl::CanvasSurface::offscreen(false));
    REQUIRE_FALSE(canvas.canvasSubmitsFrame());
    REQUIRE(canvas.colorTexture().idx == initialTex.idx);

    // Resizing the canvas resizes the offscreen FBO.
    canvas.resizeWindow(200, 100);
    REQUIRE(canvas.canvasViewport() == vcl::CanvasViewport {0, 0, 200, 100});
    REQUIRE(canvas.lastResize == vcl::Point2<vcl::uint>(200, 100));
    REQUIRE(bgfx::isValid(canvas.colorTexture()));

    // Switching to the surface of the parent binds its FBO and clears
    // colorTexture().
    auto& ctx = vcl::Context::instance();
    bgfx::FrameBufferHandle extFbh = ctx.createOffscreenFramebuffer(256, 128);
    REQUIRE(bgfx::isValid(extFbh));

    canvas.setCanvasSurface(
        vcl::CanvasSurface::parent({256, 128}, extFbh, {0, 0, 256, 128}));
    REQUIRE_FALSE(canvas.canvasSubmitsFrame());
    REQUIRE_FALSE(bgfx::isValid(canvas.colorTexture()));
    REQUIRE(canvas.frameBuffer().idx == extFbh.idx);

    // A canvas can't be moved to a window.
    REQUIRE_THROWS_AS(
        canvas.setCanvasSurface(vcl::CanvasSurface::window()),
        std::runtime_error);

    // Switching back to an offscreen surface does not destroy the FBO of the
    // parent.
    canvas.setCanvasSurface(vcl::CanvasSurface::offscreen());
    REQUIRE(canvas.canvasSubmitsFrame());
    REQUIRE(bgfx::isValid(canvas.colorTexture()));
    REQUIRE(canvas.frameBuffer().idx != extFbh.idx);

    bgfx::destroy(extFbh);
    bgfx::frame();
    bgfx::frame();
}

TEST_CASE("Two canvases share the surface of a parent in a single frame")
{
    vcl::HeadlessApplication app;
    auto&                    ctx = vcl::Context::instance();

    constexpr vcl::uint     W         = 256;
    constexpr vcl::uint     H         = 128;
    bgfx::FrameBufferHandle sharedFbh = ctx.createOffscreenFramebuffer(W, H);
    REQUIRE(bgfx::isValid(sharedFbh));

    {
        // Construct embedded canvases with zero initial size (no wasted FBO).
        PlainViewportApp left("Left", 0, 0);
        PlainViewportApp right("Right", 0, 0);

        left.setCanvasSurface(
            vcl::CanvasSurface::parent({W, H}, sharedFbh, {0, 0, W / 2, H}));
        right.setCanvasSurface(
            vcl::CanvasSurface::parent(
                {W, H}, sharedFbh, {W / 2, 0, W / 2, H}));

        REQUIRE_FALSE(left.canvasSubmitsFrame());
        REQUIRE_FALSE(right.canvasSubmitsFrame());
        REQUIRE(left.lastResize == vcl::Point2<vcl::uint>(W / 2, H));
        REQUIRE(right.lastResize == vcl::Point2<vcl::uint>(W / 2, H));

        left.setClearColor(vcl::Color::Red);
        right.setClearColor(vcl::Color::Blue);

        // Both canvases record into sharedFbh; the parent submits one frame.
        left.paintOnce();
        right.paintOnce();
        bgfx::frame();

        const auto pixels =
            readBackBGRA8Texture(bgfx::getTexture(sharedFbh, 0), W, H);

        const vcl::Color leftPixel  = pixelAt(pixels, W, W / 4, H / 2);
        const vcl::Color rightPixel = pixelAt(pixels, W, 3 * W / 4, H / 2);

        REQUIRE(leftPixel.red() > 240);
        REQUIRE(leftPixel.green() < 15);
        REQUIRE(leftPixel.blue() < 15);

        REQUIRE(rightPixel.blue() > 240);
        REQUIRE(rightPixel.red() < 15);
        REQUIRE(rightPixel.green() < 15);
    }

    // Children closed without destroying sharedFbh; the parent can still do it.
    bgfx::destroy(sharedFbh);
    bgfx::frame();
    bgfx::frame();
}

TEST_CASE("Offset CanvasViewport renders ScreenSpaceBox and TextView locally")
{
    vcl::HeadlessApplication app;

    constexpr vcl::uint W = 320;
    constexpr vcl::uint H = 160;

    OverlayViewportApp canvas("Offset Overlay", W, H);

    // Paint one full-surface red frame first: nothing of it must be left.
    canvas.setClearColor(vcl::Color::Red);
    canvas.setBox(vcl::Box2d());
    canvas.enableText(false);
    canvas.paintOnce();

    // Switch to an offset sub-rectangle inside the 320x160 offscreen FBO.
    constexpr vcl::CanvasViewport vp {64, 32, 160, 96};
    canvas.setCanvasViewport(vp);
    canvas.setClearColor(vcl::Color(20, 20, 20, 255));

    // ScreenSpaceBox in viewport coordinates [10, 50] x [10, 50]
    // -> framebuffer coordinates [74, 114) x [42, 82).
    canvas.setBox(vcl::Box2d(vcl::Point2d(10, 10), vcl::Point2d(50, 50)));
    canvas.setBoxColor(vcl::Color(0, 255, 0, 255));

    // Text in viewport coordinates (10, 60)
    // -> lower half of [64, 224) x [32, 128).
    canvas.enableText(true);
    canvas.setTextFont(vcl::VclFont::DROID_SANS, 20);
    canvas.appendStaticText({10.0f, 60.0f}, "VIEWPORT", vcl::Color::White);

    canvas.paintOnce();

    const auto pixels = readBackBGRA8Texture(canvas.colorTexture(), W, H);

    // Outside the sub-rect the canvas is black.
    REQUIRE(pixelAt(pixels, W, 20, 20) == vcl::Color::Black);
    REQUIRE(pixelAt(pixels, W, W - 20, H - 20) == vcl::Color::Black);

    // Inside the sub-rect but outside box & text, clear color is preserved.
    const vcl::Color insideBg = pixelAt(pixels, W, vp.x + 140, vp.y + 15);
    REQUIRE(insideBg.red() >= 15);
    REQUIRE(insideBg.red() <= 25);
    REQUIRE(insideBg.green() >= 15);
    REQUIRE(insideBg.green() <= 25);
    REQUIRE(insideBg.blue() >= 15);
    REQUIRE(insideBg.blue() <= 25);

    // Center of ScreenSpaceBox in framebuffer space: (64 + 30, 32 + 30).
    const vcl::Color boxCenter = pixelAt(pixels, W, vp.x + 30, vp.y + 30);
    REQUIRE(boxCenter.green() > 240);
    REQUIRE(boxCenter.red() < 15);
    REQUIRE(boxCenter.blue() < 15);

    // Text glyphs appear inside the lower half of the offset sub-rect, and
    // nowhere to the left of vp.x.
    vcl::uint whiteInSubRect = 0;
    for (vcl::uint y = vp.y + 52; y < vp.y + vp.height; ++y) {
        for (vcl::uint x = vp.x; x < vp.x + vp.width; ++x) {
            const vcl::Color c = pixelAt(pixels, W, x, y);
            if (c.red() > 180 && c.green() > 180 && c.blue() > 180)
                ++whiteInSubRect;
        }
    }
    REQUIRE(whiteInSubRect > 20);

    vcl::uint brightLeftOfViewport = 0;
    for (vcl::uint y = 0; y < H; ++y) {
        for (vcl::uint x = 0; x < vp.x; ++x) {
            const vcl::Color c = pixelAt(pixels, W, x, y);
            if (c.red() > 30 || c.green() > 30 || c.blue() > 30)
                ++brightLeftOfViewport;
        }
    }
    REQUIRE(brightLeftOfViewport == 0);
}

TEST_CASE("The size of the canvas does not depend on the viewport")
{
    using Size = vcl::Point2<vcl::uint>;

    vcl::HeadlessApplication app;
    PlainViewportApp         canvas("Size", 200, 100);

    SECTION("Offscreen surface")
    {
        const bgfx::TextureHandle texture = canvas.colorTexture();

        canvas.setCanvasViewport({
            {0, 0, 50, 40}
        });
        canvas.paintOnce();
        REQUIRE(canvas.canvasSize() == Size(200, 100));
        REQUIRE(canvas.colorTexture().idx == texture.idx);

        // only the part of the viewport inside the canvas is used
        canvas.setCanvasViewport({
            {150, 20, 100, 200}
        });
        canvas.paintOnce();
        REQUIRE(
            canvas.canvasViewport() == vcl::CanvasViewport {150, 20, 50, 80});
        REQUIRE(canvas.lastResize == Size(50, 80));
        REQUIRE(canvas.canvasSize() == Size(200, 100));
        REQUIRE(canvas.colorTexture().idx == texture.idx);
    }

    SECTION("Surface of the parent")
    {
        auto&                   ctx = vcl::Context::instance();
        bgfx::FrameBufferHandle fbh = ctx.createOffscreenFramebuffer(256, 128);

        // the canvas is only its area: if nobody sets the viewport, all of it
        canvas.setCanvasSurface(
            vcl::CanvasSurface::parent({256, 128}, fbh, {50, 20, 150, 90}));
        REQUIRE(canvas.canvasSize() == Size(150, 90));
        REQUIRE(canvas.canvasViewport() == vcl::CanvasViewport {0, 0, 150, 90});
        REQUIRE(canvas.lastResize == Size(150, 90));

        // only the part of the area inside the surface is used
        canvas.setCanvasSurface(
            vcl::CanvasSurface::parent({256, 128}, fbh, {200, 20, 150, 200}));
        REQUIRE(canvas.canvasSize() == Size(56, 108));

        // only the parent changes the size of the area
        canvas.resizeWindow(300, 50);
        REQUIRE(canvas.canvasSize() == Size(56, 108));

        // the image has the size of the canvas, until it is resized
        canvas.setCanvasSurface(vcl::CanvasSurface::offscreen());
        REQUIRE(canvas.canvasSize() == Size(56, 108));
        REQUIRE(bgfx::isValid(canvas.colorTexture()));
        canvas.resizeWindow(300, 50);
        REQUIRE(canvas.canvasSize() == Size(300, 50));
        REQUIRE(canvas.canvasViewport() == vcl::CanvasViewport {0, 0, 300, 50});

        bgfx::destroy(fbh);
    }
}

TEST_CASE("The drawers know when the area of the canvas changes")
{
    vcl::HeadlessApplication app;
    auto&                    ctx = vcl::Context::instance();
    bgfx::FrameBufferHandle  fbh = ctx.createOffscreenFramebuffer(256, 128);

    auto surface = [&](const vcl::CanvasRect& area) {
        return vcl::CanvasSurface::parent({256, 128}, fbh, area);
    };

    {
        PlainViewportApp canvas("Area", 0, 0);
        canvas.setCanvasSurface(surface({0, 0, 100, 100}));
        canvas.setCanvasViewport({
            {0, 0, 10, 10}
        });
        canvas.paintOnce();

        // also if the viewport is the same: it may depend on the canvas
        canvas.resizes = 0;
        canvas.setCanvasSurface(surface({0, 0, 120, 100}));
        REQUIRE(canvas.resizes == 1);

        // moving it is not a resize
        canvas.setCanvasSurface(surface({30, 20, 120, 100}));
        canvas.setCanvasSurface(surface({30, 20, 120, 100}));
        REQUIRE(canvas.resizes == 1);
    }

    bgfx::destroy(fbh);
}

// The drawers draw the same picture in a canvas on its own and in a canvas that
// is a part of the surface of its parent, and nothing outside it.
template<typename App>
void requireSamePictureInAnArea(auto&& setScene)
{
    vcl::HeadlessApplication  app;
    constexpr vcl::uint       W = 320;
    constexpr vcl::uint       H = 200;
    constexpr vcl::CanvasRect AREA {90, 30, 180, 130};
    const vcl::Color          PARENT_COLOR = vcl::Color::Magenta;

    auto&                   ctx = vcl::Context::instance();
    bgfx::FrameBufferHandle fbh = ctx.createOffscreenFramebuffer(W, H);

    {
        // the parent draws first
        PlainViewportApp parent("Parent", 0, 0);
        parent.setCanvasSurface(
            vcl::CanvasSurface::parent({W, H}, fbh, {0, 0, W, H}));
        parent.setClearColor(PARENT_COLOR);

        App inArea("In an area", 0, 0);
        inArea.setCanvasSurface(vcl::CanvasSurface::parent({W, H}, fbh, AREA));
        App alone("Alone", AREA.width, AREA.height);
        setScene(inArea);
        setScene(alone);

        parent.paintOnce();
        inArea.paintOnce();
        alone.paintOnce(); // it submits the frame

        const auto all = readBackBGRA8Texture(bgfx::getTexture(fbh, 0), W, H);
        const auto expected =
            readBackBGRA8Texture(alone.colorTexture(), AREA.width, AREA.height);

        // there is something to compare
        REQUIRE(
            std::count(expected.begin(), expected.end(), expected[0]) <
            0.9 * expected.size());

        vcl::uint different = 0, touchedOutside = 0;
        for (vcl::uint y = 0; y < H; ++y) {
            for (vcl::uint x = 0; x < W; ++x) {
                const vcl::Color c = pixelAt(all, W, x, y);
                if (x >= AREA.x && x < AREA.x + AREA.width && y >= AREA.y &&
                    y < AREA.y + AREA.height) {
                    different +=
                        c !=
                        pixelAt(expected, AREA.width, x - AREA.x, y - AREA.y);
                }
                else {
                    touchedOutside += c != PARENT_COLOR;
                }
            }
        }
        // a line or an edge exactly between two pixels can be rounded
        // differently
        REQUIRE(different < 20);
        REQUIRE(touchedOutside == 0);
    }

    bgfx::destroy(fbh);
    bgfx::frame();
    bgfx::frame();
}

TEST_CASE("A canvas in an area of its parent draws as on its own")
{
    SECTION("A viewer with a text, in its viewport")
    {
        requireSamePictureInAnArea<ViewerViewportApp>([](auto& viewer) {
            setSphereScene(viewer, vcl::Color::Blue);
            viewer.enableText(true);
            viewer.appendStaticText({5, 5}, "AREA", vcl::Color::White);
            viewer.setCanvasViewport({
                {40, 10, 110, 100}
            });
        });
    }

    SECTION("A split screen")
    {
        requireSamePictureInAnArea<SplitScreenApp>([](auto&) {});
    }
}

TEST_CASE("A chosen viewport is kept when the window is resized")
{
    vcl::HeadlessApplication      app;
    PlainViewportApp              canvas("Resize", 200, 100);
    constexpr vcl::CanvasViewport vp {50, 20, 100, 60};

    canvas.setCanvasViewport(vp);
    canvas.paintOnce();
    canvas.resizeWindow(300, 200);
    REQUIRE(canvas.canvasViewport() == vp);
    REQUIRE(canvas.lastResize == vp.size());

    // clipped while the window is too small, then as it was
    canvas.resizeWindow(100, 200);
    REQUIRE(canvas.canvasViewport() == vcl::CanvasViewport {50, 20, 50, 60});
    REQUIRE(canvas.lastResize == vcl::Point2<vcl::uint>(50, 60));
    canvas.resizeWindow(300, 200);
    REQUIRE(canvas.canvasViewport() == vp);
    REQUIRE(canvas.lastResize == vp.size());
}

TEST_CASE("A drawer sets the viewport from the next paint")
{
    vcl::HeadlessApplication      app;
    PlainViewportApp              canvas("Drawer", 200, 100);
    constexpr vcl::CanvasViewport whole {0, 0, 200, 100};
    constexpr vcl::CanvasViewport vp {50, 20, 100, 60};

    // the viewport does not change during the paint that sets it
    canvas.duringDraw = [&] {
        canvas.setCanvasViewport(vp);
        REQUIRE(canvas.canvasViewport() == whole);
    };
    canvas.resetUpdateCount();
    canvas.paintOnce();
    REQUIRE(canvas.canvasViewport() == whole);
    REQUIRE(canvas.updateCount() == 1); // it asks for the next paint

    // setting the same viewport at each paint does not ask for other paints
    canvas.duringDraw = [&] {
        REQUIRE(canvas.canvasViewport() == vp);
        REQUIRE(canvas.lastResize == vp.size());
        canvas.setCanvasViewport(vp);
    };
    canvas.paintOnce();
    REQUIRE(canvas.canvasViewport() == vp);
    REQUIRE(canvas.updateCount() == 1);

    // back to the whole canvas
    canvas.duringDraw = nullptr;
    canvas.setCanvasViewport(std::nullopt);
    REQUIRE(canvas.canvasViewport() == vp);
    REQUIRE(canvas.updateCount() == 2);
    canvas.paintOnce();
    REQUIRE(canvas.canvasViewport() == whole);
    REQUIRE(canvas.lastResize == whole.size());
}

TEST_CASE("A viewer draws the same scene in a part of the canvas")
{
    vcl::HeadlessApplication      app;
    constexpr vcl::uint           W = 320;
    constexpr vcl::uint           H = 200;
    constexpr vcl::CanvasViewport vp {90, 40, 140, 120};

    // in a part of its canvas, and in a canvas of the size of that part
    ViewerViewportApp part("Part", W, H);
    ViewerViewportApp whole("Whole", vp.width, vp.height);
    part.setCanvasViewport(vp);
    for (ViewerViewportApp* viewer : {&part, &whole}) {
        setSphereScene(*viewer, vcl::Color::Blue);
        viewer->paintOnce();
    }

    const auto partPixels = readBackBGRA8Texture(part.colorTexture(), W, H);
    const auto wholePixels =
        readBackBGRA8Texture(whole.colorTexture(), vp.width, vp.height);

    vcl::uint scene = 0, different = 0, notBlackOutside = 0;
    for (vcl::uint y = 0; y < H; ++y) {
        for (vcl::uint x = 0; x < W; ++x) {
            const vcl::Color c = pixelAt(partPixels, W, x, y);
            if (x >= vp.x && x < vp.x + vp.width && y >= vp.y &&
                y < vp.y + vp.height) {
                scene += c != vcl::Color::Blue;
                different +=
                    c != pixelAt(wholePixels, vp.width, x - vp.x, y - vp.y);
            }
            else {
                notBlackOutside += c != vcl::Color::Black;
            }
        }
    }
    REQUIRE(scene > 1000);
    // a line or an edge exactly between two pixels can be rounded differently
    REQUIRE(different < 20);
    REQUIRE(notBlackOutside == 0);
}

// Other drawers, e.g. the ones of ImGui, draw on the whole canvas.
TEST_CASE("With an empty viewport the drawers draw, the viewer does not")
{
    vcl::HeadlessApplication app;
    constexpr vcl::uint      W = 128;
    constexpr vcl::uint      H = 96;
    ViewerViewportApp        viewer("Empty", W, H);

    setSphereScene(viewer, vcl::Color::Blue);

    vcl::uint draws   = 0;
    viewer.duringDraw = [&] { ++draws; };

    auto countPixels = [&](const vcl::Color& color) {
        const auto pixels = readBackBGRA8Texture(viewer.colorTexture(), W, H);
        return vcl::uint(std::count(pixels.begin(), pixels.end(), color));
    };

    viewer.paintOnce();
    REQUIRE(draws == 1);
    REQUIRE(countPixels(vcl::Color::Blue) < W * H - 1000);

    // empty, or entirely outside the canvas
    for (const vcl::CanvasViewport vp : {
             vcl::CanvasViewport {30, 20, 0,  60},
             vcl::CanvasViewport {W,  20, 50, 60}
    }) {
        draws = 0;
        viewer.setCanvasViewport(vp);
        viewer.paintOnce();
        REQUIRE(viewer.lastResize == vcl::Point2<vcl::uint>(0, 0));
        REQUIRE(draws == 1);
        REQUIRE(countPixels(vcl::Color::Black) == W * H);
    }
}

TEST_CASE("The drawers receive only the mouse presses in the viewport")
{
    vcl::HeadlessApplication app;
    MouseViewportApp         canvas("Mouse", 256, 256);
    canvas.setCanvasViewport({
        {100, 40, 100, 80}
    });
    canvas.paintOnce();

    canvas.mousePress(99, 60);
    canvas.mousePress(150, 121);
    canvas.mouseDoubleClick(201, 60);
    REQUIRE(canvas.positions.empty());

    // a drag that starts in the viewport can go on outside
    canvas.mousePress(110, 60);
    canvas.mouseMove(90, 60);
    canvas.mouseRelease(90, 60);
    REQUIRE(canvas.positions.size() == 3);

    canvas.setCanvasViewport({
        {0, 0, 0, 0}
    });
    canvas.paintOnce();
    canvas.mousePress(0, 0);
    REQUIRE(canvas.positions.size() == 3);
}

// The window managers give the mouse position in canvas coordinates.
TEST_CASE("Drawers receive the mouse position in the viewport")
{
    vcl::HeadlessApplication app;
    MouseViewportApp         canvas("Mouse", 256, 256);
    canvas.setCanvasViewport({
        {100, 40, 100, 80}
    });
    canvas.paintOnce();

    canvas.mouseMove(100, 40);
    canvas.mousePress(110.5, 60);
    canvas.mouseRelease(200, 120);
    canvas.mouseDoubleClick(150, 80);
    canvas.mouseMove(90, 0); // outside the viewport

    const std::vector<vcl::Point2d> expected = {
        {0,    0  },
        {10.5, 20 },
        {100,  80 },
        {50,   40 },
        {-10,  -40}
    };
    REQUIRE(canvas.positions == expected);
}

TEST_CASE("Readbacks on the surface of a parent with an offset viewport")
{
    vcl::HeadlessApplication app;
    auto&                    ctx = vcl::Context::instance();

    constexpr vcl::uint           PARENT_W  = 320;
    constexpr vcl::uint           PARENT_H  = 160;
    constexpr vcl::CanvasRect     AREA      = {100, 10, 200, 140};
    constexpr vcl::CanvasViewport VP        = {20, 10, 160, 120};
    bgfx::FrameBufferHandle       sharedFbh =
        ctx.createOffscreenFramebuffer(PARENT_W, PARENT_H);
    REQUIRE(bgfx::isValid(sharedFbh));

    {
        ViewerViewportApp viewer("Parent Readbacks", 0, 0);
        viewer.setCanvasSurface(
            vcl::CanvasSurface::parent({PARENT_W, PARENT_H}, sharedFbh, AREA));
        viewer.setCanvasViewport(VP);
        viewer.paintOnce(); // from now on, the viewport is VP
        setSphereScene(viewer, vcl::Color(10, 20, 60, 255));

        auto stepParentUntil = [&](auto&& donePred) {
            for (int i = 0; i < 16 && !donePred(); ++i) {
                viewer.paintOnce();
                const uint32_t f = bgfx::frame();
                viewer.frameSubmitted(f);
            }
        };

        // 1. Screenshot of the size of the viewport; unsubmitted pending read
        // must not trigger update() in frameSubmitted() before paintOnce()
        // runs.
        vcl::Image shot;
        REQUIRE(viewer.screenshot(shot));
        viewer.resetUpdateCount();
        const uint32_t preFrame = bgfx::frame();
        viewer.frameSubmitted(preFrame);
        REQUIRE(viewer.updateCount() == 0);

        stepParentUntil([&] { return !shot.isNull(); });
        REQUIRE_FALSE(shot.isNull());
        REQUIRE(shot.width() == VP.width);
        REQUIRE(shot.height() == VP.height);

        const vcl::Color centerPx = shot.pixel(VP.height / 2, VP.width / 2);
        const vcl::Color cornerPx = shot.pixel(2, 2);
        REQUIRE(cornerPx.red() <= 15);
        REQUIRE(cornerPx.blue() >= 50);
        REQUIRE(centerPx != cornerPx);

        // 2. Depth readback in viewport coordinates (bounds + hit/miss).
        REQUIRE_FALSE(
            viewer.requestDepth({int(VP.width), int(VP.height / 2)}, nullptr));

        std::optional<float> centerDepth;
        REQUIRE(viewer.requestDepth(
            {int(VP.width / 2), int(VP.height / 2)},
            [&](const vcl::ReadBufferTypes::ReadData& data) {
                centerDepth =
                    std::get<vcl::ReadBufferTypes::FloatData>(data).at(0);
            }));
        stepParentUntil([&] { return centerDepth.has_value(); });
        REQUIRE(centerDepth.has_value());
        REQUIRE(*centerDepth < 1.0f);

        std::optional<float> cornerDepth;
        REQUIRE(viewer.requestDepth(
            {2, 2}, [&](const vcl::ReadBufferTypes::ReadData& data) {
                cornerDepth =
                    std::get<vcl::ReadBufferTypes::FloatData>(data).at(0);
            }));
        stepParentUntil([&] { return cornerDepth.has_value(); });
        REQUIRE(cornerDepth.has_value());
        REQUIRE(*cornerDepth == 1.0f);

        // 3. ID readback in viewport coordinates (hit at center).
        std::optional<vcl::uint> hitObjectId;
        REQUIRE(viewer.requestId(
            {int(VP.width / 2), int(VP.height / 2)},
            [&](const vcl::ReadBufferTypes::ReadData& data) {
                const auto& bytes =
                    std::get<vcl::ReadBufferTypes::ByteData>(data);
                REQUIRE(bytes.size() == 8);
                const uint32_t objCustom =
                    vcl::Color(bytes[0], bytes[1], bytes[2], bytes[3]).abgr();
                hitObjectId = objCustom;
            }));
        stepParentUntil([&] { return hitObjectId.has_value(); });
        REQUIRE(hitObjectId.has_value());
        REQUIRE(*hitObjectId != vcl::UINT_NULL);
    }

    bgfx::destroy(sharedFbh);
    bgfx::frame();
    bgfx::frame();
}

TEST_CASE(
    "Closing a canvas of a parent with an in-flight readback does not call "
    "bgfx::frame")
{
    {
        vcl::HeadlessApplication app;
        auto&                    ctx = vcl::Context::instance();

        constexpr vcl::uint     W         = 128;
        constexpr vcl::uint     H         = 96;
        bgfx::FrameBufferHandle sharedFbh = ctx.createOffscreenFramebuffer(W, H);
        REQUIRE(bgfx::isValid(sharedFbh));

        vcl::Image shot;
        const uint32_t frameBefore = bgfx::frame();

        {
            PlainViewportApp canvas("InFlight Close", 0, 0);
            canvas.setCanvasSurface(
                vcl::CanvasSurface::parent({W, H}, sharedFbh, {0, 0, W, H}));
            canvas.setClearColor(vcl::Color::Green);

            REQUIRE(canvas.screenshot(shot));
            // Submits the offscreen readback without calling bgfx::frame().
            canvas.paintOnce();
            // Canvas destructor runs onClose() with a submitted readback.
        }

        // onClose() must not have advanced bgfx's global frame counter.
        const uint32_t frameAfter = bgfx::frame();
        REQUIRE(frameAfter == frameBefore + 1);

        // Advance enough frames for bgfx to finish writing the waiting buffer
        // and collect it cleanly; the cleared callback must not have fired.
        uint32_t lastFrame = frameAfter;
        for (int i = 0; i < 4; ++i) {
            lastFrame = bgfx::frame();
            ctx.releaseWaitingResources(lastFrame);
        }
        REQUIRE(shot.isNull());

        bgfx::destroy(sharedFbh);
        bgfx::frame();
        bgfx::frame();
    }

    // Also verify clean Context::~Context() draining without deadlock when a
    // waiting readback is still in flight at context shutdown.
    {
        vcl::HeadlessApplication app;
        auto&                    ctx = vcl::Context::instance();

        constexpr vcl::uint     W         = 64;
        constexpr vcl::uint     H         = 64;
        bgfx::FrameBufferHandle sharedFbh = ctx.createOffscreenFramebuffer(W, H);
        REQUIRE(bgfx::isValid(sharedFbh));

        vcl::Image shot;
        {
            PlainViewportApp canvas("Shutdown Drain", 0, 0);
            canvas.setCanvasSurface(
                vcl::CanvasSurface::parent({W, H}, sharedFbh, {0, 0, W, H}));
            REQUIRE(canvas.screenshot(shot));
            canvas.paintOnce();
        }
        bgfx::destroy(sharedFbh);
        // HeadlessApplication shuts down Context immediately with the waiting
        // readback still pending.
    }
}

TEST_CASE(
    "Closing a canvas of a parent mid-frame preserves queued draws and "
    "defers view-ID recycling")
{
    vcl::HeadlessApplication app;
    auto&                    ctx = vcl::Context::instance();

    constexpr vcl::uint     W         = 128;
    constexpr vcl::uint     H         = 128;
    bgfx::FrameBufferHandle sharedFbh = ctx.createOffscreenFramebuffer(W, H);
    REQUIRE(bgfx::isValid(sharedFbh));

    // Frame 1: fill sharedFbh with Blue so we have a known baseline.
    {
        PlainViewportApp baseline("Baseline", 0, 0);
        baseline.setCanvasSurface(
            vcl::CanvasSurface::parent({W, H}, sharedFbh, {0, 0, W, H}));
        baseline.setClearColor(vcl::Color::Blue);
        baseline.paintOnce();
        const uint32_t f1 = bgfx::frame();
        baseline.frameSubmitted(f1);
    }
    ctx.releaseWaitingResources(bgfx::frame());

    // Frame 2: paint Red into sharedFbh, close the canvas BEFORE bgfx::frame(),
    // and immediately allocate a new canvas before submission.
    vcl::uint closedViewId = BGFX_INVALID_VIEW;
    {
        PlainViewportApp closing("Closing Mid-Frame", 0, 0);
        closing.setCanvasSurface(
            vcl::CanvasSurface::parent({W, H}, sharedFbh, {0, 0, W, H}));
        closing.setClearColor(vcl::Color::Red);
        closedViewId = closing.canvasViewId();
        closing.paintOnce();
    }

    PlainViewportApp replacement("Replacement", 0, 0);
    // The waiting view ID must NOT have been recycled before bgfx::frame().
    REQUIRE(replacement.canvasViewId() != closedViewId);

    const uint32_t f2 = bgfx::frame();

    // The queued Red clear must have rendered into sharedFbh rather than being
    // detached to the default backbuffer.
    const auto       pixels = readBackBGRA8Texture(bgfx::getTexture(sharedFbh, 0), W, H);
    const vcl::Color center = pixelAt(pixels, W, W / 2, H / 2);
    REQUIRE(center.red() > 240);
    REQUIRE(center.green() < 15);
    REQUIRE(center.blue() < 15);

    // After the parent submits f2, the view ID can be recycled.
    ctx.releaseWaitingResources(f2);

    bgfx::destroy(sharedFbh);
    bgfx::frame();
    bgfx::frame();
}
