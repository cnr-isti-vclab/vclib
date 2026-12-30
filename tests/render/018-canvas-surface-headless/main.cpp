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
#include <vclib/render/drawers/plain_drawer.h>
#include <vclib/render/drawers/viewer_drawer.h>
#include <vclib/render/headless_manager.h>
#include <vclib/render/render_app.h>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace {

template<typename App>
class TestWindowManager : public vcl::HeadlessManager<App>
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

    void giveParentSurface(const vcl::ParentSurface& surface)
    {
        App::WM::setParentSurface(app(), surface);
    }

    bgfx::TextureHandle colorTexture() const
    {
        return bgfx::getTexture(app()->frameBuffer(), 0);
    }

    void frameSubmitted(uint32_t frame)
    {
        App::WM::frameSubmitted(app(), frame);
    }

    void paintOnce() { App::WM::paint(app()); }

private:
    App* app() { return static_cast<App*>(this); }

    const App* app() const { return static_cast<const App*>(this); }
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

        const vcl::CanvasRect c     = DRW::canvasFrameBufferRect(derived());
        const vcl::uint       half  = c.width / 2;
        const uint32_t        RED   = 0xff0000ff;
        const uint32_t        GREEN = 0x00ff00ff;

        drawHalf(mViews[0], {c.x, c.y, half, c.height}, RED);
        drawHalf(mViews[1], {c.x + half, c.y, c.width - half, c.height}, GREEN);
    }

private:
    void drawHalf(
        bgfx::ViewId           view,
        const vcl::CanvasRect& rect,
        uint32_t               color)
    {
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

    vcl::uint canvasViewId() const { return App::DRW::canvasViewId(derived()); }

    vcl::Point2<vcl::uint> canvasSize() const
    {
        return App::DRW::canvasSize(derived());
    }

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
    readRegion.handle         = readTex;
    const uint32_t readyFrame = bgfx::read(readRegion, raw.data());

    uint32_t currFrame = 0;
    for (int i = 0; i < 16 && currFrame < readyFrame; ++i) {
        currFrame = bgfx::frame();
    }
    REQUIRE(currFrame >= readyFrame);

    bgfx::destroy(readTex);
    ctx.releaseViewId(viewId);
    bgfx::frame();
    bgfx::frame();

    const bool originBottomLeft = bgfx::getCaps()->originBottomLeft;
    std::vector<vcl::Color> pixels(width * height);
    for (vcl::uint y = 0; y < height; ++y) {
        const vcl::uint srcY = originBottomLeft ? (height - 1 - y) : y;
        for (vcl::uint x = 0; x < width; ++x) {
            const size_t idx = (size_t(srcY) * width + x) * 4;
            // BGRA8 byte order: [B, G, R, A]
            pixels[size_t(y) * width + x] = vcl::Color(
                raw[idx + 2], raw[idx + 1], raw[idx + 0], raw[idx + 3]);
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

using PlainApp =
    vcl::RenderApp<TestWindowManager, vcl::Canvas, ClearAndProbeDrawer>;

using OverlayApp = vcl::RenderApp<
    TestWindowManager,
    vcl::Canvas,
    ScreenSpaceBoxDrawer,
    vcl::TextDrawer>;

using ViewerApp = vcl::RenderApp<
    TestWindowManager,
    vcl::Canvas,
    vcl::ViewerDrawer,
    vcl::TextDrawer,
    ClearAndProbeDrawer>;

using SplitScreenApp =
    vcl::RenderApp<TestWindowManager, vcl::Canvas, SplitScreenDrawer>;

// The viewer shows a sphere on the given background.
void setSphereScene(ViewerApp& viewer, const vcl::Color& background)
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

TEST_CASE("A canvas has its own surface, or an area of the one of its parent")
{
    using Size = vcl::Point2<vcl::uint>;

    vcl::HeadlessApplication app;
    PlainApp                 canvas("Surfaces", 128, 96);

    // without a window, its own surface is an image
    REQUIRE(canvas.canvasSize() == Size(128, 96));
    REQUIRE(bgfx::isValid(canvas.colorTexture()));
    canvas.resizeWindow(200, 100);
    REQUIRE(canvas.canvasSize() == Size(200, 100));
    REQUIRE(canvas.lastResize == Size(200, 100));
    REQUIRE(bgfx::isValid(canvas.colorTexture()));

    // the surfaces of the parent: e.g. its window, and an image that it shows
    auto& ctx    = vcl::Context::instance();
    auto  window = ctx.createOffscreenFramebuffer(256, 128);
    auto  image  = ctx.createOffscreenFramebuffer(60, 50);

    canvas.giveParentSurface({
        {256, 128},
        {50, 20, 150, 90},
        window
    });
    REQUIRE(canvas.frameBuffer().idx == window.idx);
    REQUIRE(canvas.canvasSize() == Size(150, 90));
    REQUIRE(canvas.lastResize == Size(150, 90));

    canvas.giveParentSurface({
        {60, 50},
        {0, 0, 60, 50},
        image
    });
    REQUIRE(canvas.frameBuffer().idx == image.idx);
    REQUIRE(canvas.canvasSize() == Size(60, 50));

    // only the part of the area inside the surface is used
    canvas.giveParentSurface({
        {256, 128},
        {200, 20, 150, 200},
        window
    });
    REQUIRE(canvas.canvasSize() == Size(56, 108));

    // only the parent changes the size of the area
    canvas.resizeWindow(300, 50);
    REQUIRE(canvas.canvasSize() == Size(56, 108));

    bgfx::destroy(window);
    bgfx::destroy(image);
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
        PlainApp left("Left", 0, 0);
        PlainApp right("Right", 0, 0);

        left.giveParentSurface({
            {W, H},
            {0, 0, W / 2, H},
            sharedFbh
        });
        right.giveParentSurface({
            {W, H},
            {W / 2, 0, W / 2, H},
            sharedFbh
        });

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

TEST_CASE("A canvas without area draws nothing")
{
    vcl::HeadlessApplication app;
    constexpr vcl::uint      W   = 64;
    constexpr vcl::uint      H   = 48;
    auto&                    ctx = vcl::Context::instance();
    bgfx::FrameBufferHandle  fbh = ctx.createOffscreenFramebuffer(W, H);

    {
        PlainApp parent("Parent", 0, 0);
        parent.giveParentSurface({
            {W, H},
            {0, 0, W, H},
            fbh
        });
        parent.setClearColor(vcl::Color::Blue);

        // empty, or entirely outside the surface
        const vcl::CanvasRect area = GENERATE(
            vcl::CanvasRect {30, 20, 0, 10}, vcl::CanvasRect {W, 20, 10, 10});
        PlainApp canvas("Empty", 0, 0);
        canvas.giveParentSurface({
            {W, H},
            area, fbh
        });
        canvas.setClearColor(vcl::Color::Red);
        REQUIRE(canvas.canvasSize() == vcl::Point2<vcl::uint>(0, 0));

        vcl::Image shot;
        REQUIRE_FALSE(canvas.screenshot(shot));
        REQUIRE_FALSE(canvas.requestDepth({0, 0}, nullptr));

        parent.paintOnce();
        canvas.paintOnce();
        bgfx::frame();
        const auto pixels =
            readBackBGRA8Texture(bgfx::getTexture(fbh, 0), W, H);
        REQUIRE(
            std::count(pixels.begin(), pixels.end(), vcl::Color::Blue) ==
            W * H);
    }

    bgfx::destroy(fbh);
    bgfx::frame();
    bgfx::frame();
}

TEST_CASE("The drawers know when the area of the canvas changes")
{
    vcl::HeadlessApplication app;
    auto&                    ctx = vcl::Context::instance();
    bgfx::FrameBufferHandle  fbh = ctx.createOffscreenFramebuffer(256, 128);

    auto surface = [&](const vcl::CanvasRect& area) {
        return vcl::ParentSurface {
            {256, 128},
            area, fbh
        };
    };

    {
        PlainApp canvas("Area", 0, 0);
        canvas.giveParentSurface(surface({0, 0, 100, 100}));
        canvas.resizes = 0;
        canvas.giveParentSurface(surface({0, 0, 120, 100}));
        REQUIRE(canvas.resizes == 1);

        // moving it is not a resize
        canvas.giveParentSurface(surface({30, 20, 120, 100}));
        canvas.giveParentSurface(surface({30, 20, 120, 100}));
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
        PlainApp parent("Parent", 0, 0);
        parent.giveParentSurface({
            {W, H},
            {0, 0, W, H},
            fbh
        });
        parent.setClearColor(PARENT_COLOR);

        App inArea("In an area", 0, 0);
        inArea.giveParentSurface({
            {W, H},
            AREA, fbh
        });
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
    SECTION("A box and a text")
    {
        requireSamePictureInAnArea<OverlayApp>([](auto& canvas) {
            canvas.setClearColor(vcl::Color::Red);
            canvas.setBox({
                {10, 10 },
                {90, 100}
            });
            canvas.setBoxColor(vcl::Color::Green);
            canvas.enableText(true);
            canvas.appendStaticText({5, 5}, "AREA", vcl::Color::White);
        });
    }

    SECTION("A viewer with a text")
    {
        requireSamePictureInAnArea<ViewerApp>([](auto& viewer) {
            setSphereScene(viewer, vcl::Color::Blue);
            viewer.enableText(true);
            viewer.appendStaticText({5, 5}, "AREA", vcl::Color::White);
        });
    }

    SECTION("A split screen")
    {
        requireSamePictureInAnArea<SplitScreenApp>([](auto&) {});
    }
}

TEST_CASE("Readbacks of a canvas in an area of its parent")
{
    vcl::HeadlessApplication app;
    auto&                    ctx = vcl::Context::instance();

    constexpr vcl::uint       PARENT_W = 320;
    constexpr vcl::uint       PARENT_H = 160;
    constexpr vcl::CanvasRect AREA     = {120, 20, 160, 120};
    bgfx::FrameBufferHandle   sharedFbh =
        ctx.createOffscreenFramebuffer(PARENT_W, PARENT_H);
    REQUIRE(bgfx::isValid(sharedFbh));

    {
        ViewerApp viewer("Parent Readbacks", 0, 0);
        viewer.giveParentSurface({
            {PARENT_W, PARENT_H},
            AREA, sharedFbh
        });
        setSphereScene(viewer, vcl::Color(10, 20, 60, 255));

        auto stepParentUntil = [&](auto&& donePred) {
            for (int i = 0; i < 16 && !donePred(); ++i) {
                viewer.paintOnce();
                const uint32_t f = bgfx::frame();
                viewer.frameSubmitted(f);
            }
        };

        // 1. Screenshot of the size of the canvas; unsubmitted pending read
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
        REQUIRE(shot.width() == AREA.width);
        REQUIRE(shot.height() == AREA.height);

        const vcl::Color centerPx = shot.pixel(AREA.height / 2, AREA.width / 2);
        const vcl::Color cornerPx = shot.pixel(2, 2);
        REQUIRE(cornerPx.red() <= 15);
        REQUIRE(cornerPx.blue() >= 50);
        REQUIRE(centerPx != cornerPx);

        // 2. Depth readback in canvas coordinates (bounds + hit/miss).
        REQUIRE_FALSE(viewer.requestDepth(
            {int(AREA.width), int(AREA.height / 2)}, nullptr));

        std::optional<float> centerDepth;
        REQUIRE(viewer.requestDepth(
            {int(AREA.width / 2), int(AREA.height / 2)},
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

        // 3. ID readback in canvas coordinates (hit at center).
        std::optional<vcl::uint> hitObjectId;
        REQUIRE(viewer.requestId(
            {int(AREA.width / 2), int(AREA.height / 2)},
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

        constexpr vcl::uint     W = 128;
        constexpr vcl::uint     H = 96;
        bgfx::FrameBufferHandle sharedFbh =
            ctx.createOffscreenFramebuffer(W, H);
        REQUIRE(bgfx::isValid(sharedFbh));

        vcl::Image     shot;
        const uint32_t frameBefore = bgfx::frame();

        {
            PlainApp canvas("InFlight Close", 0, 0);
            canvas.giveParentSurface({
                {W, H},
                {0, 0, W, H},
                sharedFbh
            });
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

        constexpr vcl::uint     W = 64;
        constexpr vcl::uint     H = 64;
        bgfx::FrameBufferHandle sharedFbh =
            ctx.createOffscreenFramebuffer(W, H);
        REQUIRE(bgfx::isValid(sharedFbh));

        vcl::Image shot;
        {
            PlainApp canvas("Shutdown Drain", 0, 0);
            canvas.giveParentSurface({
                {W, H},
                {0, 0, W, H},
                sharedFbh
            });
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
        PlainApp baseline("Baseline", 0, 0);
        baseline.giveParentSurface({
            {W, H},
            {0, 0, W, H},
            sharedFbh
        });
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
        PlainApp closing("Closing Mid-Frame", 0, 0);
        closing.giveParentSurface({
            {W, H},
            {0, 0, W, H},
            sharedFbh
        });
        closing.setClearColor(vcl::Color::Red);
        closedViewId = closing.canvasViewId();
        closing.paintOnce();
    }

    PlainApp replacement("Replacement", 0, 0);
    // The waiting view ID must NOT have been recycled before bgfx::frame().
    REQUIRE(replacement.canvasViewId() != closedViewId);

    const uint32_t f2 = bgfx::frame();

    // The queued Red clear must have rendered into sharedFbh rather than being
    // detached to the default backbuffer.
    const auto pixels =
        readBackBGRA8Texture(bgfx::getTexture(sharedFbh, 0), W, H);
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
